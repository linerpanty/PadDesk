// The BC1 scene in gpu.exe (seed 77) also checks sampling on the device.
// These two 4x4 blocks put the middle color next to transparent black in
// the first and second ASTC partitions respectively.
#include "../../driver/gpu/bptc.hpp"

#include <cstdio>
#include <cstdlib>

static bool check(const uint8_t (&input)[8], unsigned texel, unsigned seed, unsigned mode) {
    uint8_t pixels[16][4], encoded[16];
    bptc::decode_bc123(input, 1, pixels);
    bptc::transcode_bc1(input, encoded);
    auto bits = [&](int start, int count) {
        unsigned result = 0;
        for (int i = 0; i < count; ++i)
            result |= unsigned(encoded[(start + i) / 8] >> ((start + i) % 8) & 1) << i;
        return result;
    };
    // Two partitions, RGB and RGBA. The latter has transparent black as
    // endpoint zero and the BC1 midpoint as endpoint one, in five bits.
    if (bits(0, 13) != 0x851 || bits(13, 10) != seed || bits(23, 6) != mode) return false;
    const int start = mode == 7 ? 29 : 29 + 6 * 5;
    for (int c = 0; c < 4; ++c) {
        if (bits(start + 10 * c, 5)) return false;
        const int v = int(bits(start + 10 * c + 5, 5));
        const int got = v << 3 | v >> 2;
        const int expected = pixels[texel][c];
        if (std::abs(got - expected) > (c == 3 ? 0 : 4)) {
            std::fprintf(stderr, "BC1 seed %u channel %d got %d expected %d\n", seed, c, got, expected);
            return false;
        }
    }
    return true;
}

int main() {
    constexpr uint8_t first[] = {0xdb, 0xb2, 0x46, 0xc6, 0xa4, 0xac, 0xed, 0x31};
    constexpr uint8_t second[] = {0x99, 0x36, 0x9a, 0x9c, 0x9e, 0x69, 0x19, 0x4c};
    const bool a = check(first, 2, 368, 7);
    const bool b = check(second, 5, 183, 11);
    return a && b ? 0 : 1;
}
