#pragma once
#include <cstdint>

namespace pntvk {

// Probe a fresh, host-coherent Vulkan allocation. An exported descriptor may
// start with driver-private data (e.g. Mesa's opaque fd), not the allocation.
// Check every offset from the Vulkan side before writing through the fd.
inline bool same_mapping(volatile std::uint32_t* mapped, volatile std::uint32_t* exported) {
    constexpr std::uint32_t offsets[] = {0, 1023, 1024, 2047};
    for (auto i : offsets) mapped[i] = 0x504E5400 + i;
    __sync_synchronize();
    for (auto i : offsets)
        if (exported[i] != 0x504E5400 + i) return false;
    for (auto i : offsets) exported[i] = 0xA5A50000 + i;
    __sync_synchronize();
    for (auto i : offsets)
        if (mapped[i] != 0xA5A50000 + i) return false;
    return true;
}

}  // namespace pntvk
