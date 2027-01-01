// Offline BC1 regression. The guest's gpu.exe -v checks the Vulkan upload and sampling path.
#include "../../driver/gpu/bptc.hpp"

#include <cassert>

int main() {
    static_assert(bptc::decoded_extent(4, 0, 4, 0, 1) == 1);
    static_assert(bptc::decoded_extent(4, 0, 2, 0, 4) == 2);
    static_assert(bptc::decoded_extent(4, 4, 8, 4, 7) == 3);
    static_assert(bptc::decoded_extent(4, 0, 12, 0, 12) == 4);
    static_assert(bptc::decoded_extent(4, ~0u, 12, 0, 12) == 0);
    static_assert(bptc::decoded_extent(4, 0, 12, 4, 4) == 0);
    assert(!bptc::precise_bc1(nullptr));
    assert(!bptc::precise_bc1(""));
    assert(!bptc::precise_bc1("astc"));
    assert(!bptc::precise_bc1("rgbax"));
    assert(bptc::precise_bc1("rgba"));

    // Block 4 of gpu.exe's BC1 scene (seed 77). Its transparency mask is 0x0e63.
    // Texel 4 maps to screen (32,2), which was #63ceb5 when averaged with texel 8.
    constexpr uint8_t block[] = {0x9c, 0x3f, 0xa4, 0xe2, 0x5f, 0xbc, 0xfe, 0x51};
    constexpr uint8_t palette[][4] = {{57, 243, 231, 255}, {231, 85, 33, 255}, {144, 164, 132, 255}, {0, 0, 0, 0}};
    constexpr int index[] = {3, 3, 1, 1, 0, 3, 3, 2, 2, 3, 3, 3, 1, 0, 1, 1};
    uint8_t out[16][4];
    bptc::decode_bc123(block, 1, out);
    for (int i = 0; i < 16; ++i) assert(std::memcmp(out[i], palette[index[i]], 4) == 0);

    // The fourth index must stay opaque when the first endpoint is greater.
    constexpr uint8_t opaque[] = {255, 255, 0, 0, 0xe4, 0xe4, 0xe4, 0xe4};
    constexpr int gray[] = {255, 0, 170, 85};
    bptc::decode_bc123(opaque, 1, out);
    for (int i = 0; i < 16; ++i) {
        for (int c = 0; c < 3; ++c) assert(out[i][c] == gray[i % 4]);
        assert(out[i][3] == 255);
    }
}
