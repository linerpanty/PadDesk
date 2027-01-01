#pragma once
#include <cstdint>

namespace pn::win32k {

// Android keeps one set of images. Choose its owner under UserGuard across all
// processes, even before any of the frames have reached the display.
enum class DirectAction { keep, disable, reuse, allocate };

struct DirectOwner {
    std::uint64_t hwnd = 0, used = 0;
    std::uint32_t id = 0;

    DirectAction choose(std::uint64_t window, std::uint64_t now, std::uint32_t local_id, std::uint32_t next_id,
                        bool same_size, bool eligible, std::uint32_t presented) const {
        // The driver can tell windows apart only by size. A different size can
        // use a copy without interrupting the owner's stream.
        const bool current = id && id == local_id && next_id == id + 1;
        if (!eligible || (id && window != hwnd && now - used < 1000))
            return current && window != hwnd && !same_size ? DirectAction::keep : DirectAction::disable;
        if (current && hwnd == window && same_size && (!presented || presented == id)) return DirectAction::reuse;
        // A new Android view has no old images. Read the last frame back before
        // replacing them, then allocate on the next (ordinary) presentation.
        return presented ? DirectAction::disable : DirectAction::allocate;
    }
};

}  // namespace pn::win32k
