#include "../../driver/vulkan/mapped_memory.hpp"

#include <array>
#include <cassert>

int main() {
    std::array<std::uint32_t, 2048> mapped{}, other{};
    assert(pntvk::same_mapping(mapped.data(), mapped.data()));
    // Exported fd begins with device metadata. Even a partial match must
    // leave the entire descriptor alone so the driver can free the memory.
    other[0] = 0xCAFE;
    auto before = other;
    assert(!pntvk::same_mapping(mapped.data(), other.data()));
    assert(other == before);
    other = mapped;
    other.back() = 0xDEADBEEF;
    before = other;
    assert(!pntvk::same_mapping(mapped.data(), other.data()));
    assert(other == before);
}
