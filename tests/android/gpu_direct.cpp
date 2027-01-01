#include "../../kernel/src/win32k/direct_present.hpp"
#include "../../driver/common/protocol.hpp"

#include <cassert>
#include <cstdint>

using pn::win32k::DirectAction;
using pn::win32k::DirectOwner;

static void alternating(bool same_size, bool same_process) {
    DirectOwner owner;
    std::uint32_t local = 0, next = 1, active = 0;
    for (std::uint64_t t = 0; t < 60000; t += 8) {
        const auto a = owner.choose(1, t, local, next, local != 0, true, active);
        if (a == DirectAction::allocate) {
            local = next++;
            owner = {1, t, local};
        } else {
            assert(a == DirectAction::reuse);
            owner.used = t;
        }
        active = local;
        // A second present of the same dimensions may already have been routed
        // to this swapchain. It must be copied, never shown as the first window.
        const auto b = owner.choose(2, t + 1, same_process ? local : 0, next, same_size,
                                    t % 16 == 0, same_process && same_size ? active : 0);
        assert(b == (same_process && !same_size ? DirectAction::keep : DirectAction::disable));
        if (same_process && same_size) active = 0;
    }
    assert(next == 2); // one allocation over 15,000 presentations
}

int main() {
    static_assert(gpu::direct_surface(87, 1, 1) && gpu::direct_surface(29, 1, 1));
    static_assert(!gpu::direct_surface(91, 1, 1) && !gpu::direct_surface(93, 1, 1));
    static_assert(!gpu::direct_surface(28, 2, 1) && !gpu::direct_surface(28, 1, 2));
    gpu::Header hdr{};
    hdr.direct_swap_id = 7;
    hdr.direct_width = 640;
    hdr.direct_height = 480;
    hdr.direct_allocation = 16;
    assert(!hdr.swap_for(16, 640, 480));  // an older GPU server
    hdr.restore_direct = 1;
    assert(!hdr.swap_for(0, 640, 480));
    assert(!hdr.swap_for(17, 640, 480));  // another window, same dimensions
    assert(!hdr.swap_for(16, 640, 479));
    assert(hdr.swap_for(16, 640, 480) == 7);
    hdr.direct_swap_id = 0;
    assert(!hdr.swap_for(16, 640, 480));
    gpu::RestoreDirectCmd r{};
    assert(!r.fits(640, 480));
    r.w = 320, r.h = 150, r.x = 320, r.y = 330, r.fx = 25, r.fy = 9;
    assert(r.fits(640, 480));
    assert(!r.fits(639, 480) && !r.fits(640, 479));
    r.fx = ~0u;
    assert(!r.fits(640, 480));
    r.fx = 0, r.fy = 331;
    assert(!r.fits(640, 480));
    r.fy = 0, r.w = ~0u;
    assert(!r.fits(640, 480));
    alternating(true, true);
    alternating(false, true);
    alternating(true, false);
    alternating(false, false);

    const DirectOwner owner{12, 500, 7};
    // Cover/uncover, resize, change owner after a pause.
    assert(owner.choose(12, 501, 7, 8, true, false, 7) == DirectAction::disable);
    assert(owner.choose(12, 502, 7, 8, true, true, 0) == DirectAction::reuse);
    assert(owner.choose(12, 503, 7, 8, false, true, 0) == DirectAction::allocate);
    assert(owner.choose(13, 1499, 7, 8, true, true, 0) == DirectAction::disable);
    assert(owner.choose(13, 1500, 7, 8, true, true, 0) == DirectAction::allocate);
    // A new Android client, another process, or a frame still in flight.
    assert(owner.choose(12, 504, 7, 9, true, true, 7) == DirectAction::disable);
    assert(owner.choose(12, 505, 7, 9, true, true, 0) == DirectAction::allocate);
    assert(owner.choose(12, 506, 4, 8, true, true, 0) == DirectAction::allocate);
    assert(owner.choose(12, 507, 7, 8, true, true, 4) == DirectAction::disable);
    assert(owner.choose(13, 1501, 7, 8, true, true, 7) == DirectAction::disable);
}
