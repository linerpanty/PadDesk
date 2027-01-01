// Host test: c++ -std=c++20 tests/android/gpu_transfers.cpp -o build/gpu_transfers && build/gpu_transfers
#include "../../driver/gpu/transfers.hpp"

#include <algorithm>
#include <cassert>
#include <limits>
#include <vector>

using namespace gpu;

static void extents() {
    u32 n = 6;
    assert(!transfer_extent(0, n, 5, 1)); // RGBA cannot be rounded to a block
    assert(!transfer_extent(0, n, 5, 4)); // neither exact nor a full final block
    n = 5;
    assert(transfer_extent(0, n, 5, 1) && n == 5);
    assert(transfer_extent(0, n, 5, 4) && n == 5);
    n = 8;
    assert(transfer_extent(0, n, 5, 4) && n == 5);
    n = 4;
    assert(!transfer_extent(4, n, 5, 1));
    assert(!transfer_extent(1, n, 5, 4));
    assert(transfer_extent(4, n, 5, 4) && n == 1);
    assert(!transfer_extent(0, n, 5, 4));
    assert(!transfer_extent(5, n, 5, 1));
    assert(transfer_extent(0, n, 1, 4) && n == 1);
}

static void ranges() {
    TransferCmd k{};
    k.w = 13, k.h = 2, k.d = 1;
    k.row_pitch = 3008 * 4, k.slice_pitch = k.row_pitch * 1880;
    // A copy touching the bottom right of a high-resolution tablet frame must
    // end at the frame boundary, not a whole frame beyond the starting pixel.
    k.at.offset = 1878 * k.row_pitch + (3008 - k.w) * 4;
    assert(k.at.offset + transfer_bytes(k, 1, 4) == k.slice_pitch);
    k.d = 3;
    assert(k.at.offset + transfer_bytes(k, 1, 4) == 3 * k.slice_pitch);
    k.w = 7, k.h = 9, k.d = 2;
    k.row_pitch = 64, k.slice_pitch = 1024;
    assert(transfer_bytes(k, 4, 8) == 1024 + 2 * 64 + 2 * 8);
    k.row_pitch = k.slice_pitch = 0;
    assert(transfer_bytes(k, 4, 16) == 2 * 3 * 2 * 16);
    k.d = 0;
    assert(transfer_bytes(k, 4, 16) == 0);
}

static void uploads() {
    u64 used = 0, offset = 0;
    std::vector<u8> page(kDecodedPage);
    std::vector<u64> mips;
    // A chain of eight decoded levels still fits the original small page.
    for (unsigned side = 128; side; side >>= 1) {
        const u64 size = std::max(4u, side) * std::max(4u, side) * 4;
        assert(decoded_capacity(size) == kDecodedPage);
        assert(reserve_staging(used, kDecodedPage, size, 256, offset));
        assert(offset % 256 == 0 && used == offset + size);
        std::fill_n(page.data() + offset, size, u8(side));
        mips.push_back(offset);
    }
    assert(mips.size() == 8);
    // ASTC blocks and constants can share the same slab with larger alignment.
    assert(reserve_staging(used, kDecodedPage, 16, 1024, offset));
    assert(offset % 1024 == 0 && used == offset + 16);
    for (unsigned i = 0; i < mips.size(); ++i) assert(page[mips[i]] == 128u >> i);

    const u64 old = used, at = offset;
    assert(!reserve_staging(used, kDecodedPage, kDecodedPage - used, 256, offset));
    assert(used == old && offset == at);
    assert(decoded_capacity(kDecodedPage + 1) == kDecodedPage + 1);
    used = 0;  // recycled after a fence
    for (unsigned i = 0; i < 4; ++i) {
        assert(reserve_staging(used, kDecodedPage, kDecodedPage / 4, 256, offset));
        assert(offset == i * kDecodedPage / 4);
    }
    assert(!reserve_staging(used, kDecodedPage, 1, 256, offset));
    const u64 max = std::numeric_limits<u64>::max();
    used = max - 1;
    assert(!reserve_staging(used, max, 1, 256, offset));
    assert(!reserve_staging(used, max, max, 1, offset));
    assert(!reserve_staging(used, max, 1, 0, offset));
    assert(!reserve_staging(used, max, 1, 3, offset));
    assert(used == max - 1);
}

int main() {
    extents();
    ranges();
    uploads();
}
