// Blocks to texels, or to blocks of another kind, for GPUs without them. After the Khronos Data Format Specification: BC1 to BC3 are
// "S3TC compressed texture image formats", BC4 and BC5 "RGTC", BC6H and BC7 "BPTC".
#pragma once
#include <cstdint>
#include <cstring>

namespace bptc {
void decode_bc7(const uint8_t block[16], uint8_t out[16][4]);
void decode_bc6h(const uint8_t block[16], bool is_signed, uint16_t out[16][4]);  // half floats
void decode_bc123(const uint8_t* block, int which, uint8_t out[16][4]);
void decode_bc4(const uint8_t block[8], bool is_signed, uint8_t* out, int step);  // a texel every step bytes: BC5 is two of them

// An edge BC block still represents four texels, even at a 1x1 mip.
// Once expanded, only the texels inside both images can be copied.
constexpr uint32_t decoded_extent(uint32_t n, uint32_t at, uint32_t src, uint32_t dest, uint32_t dst) {
    if (at >= src || dest >= dst) return 0;
    const uint32_t room = src - at < dst - dest ? src - at : dst - dest;
    return n < room ? n : room;
}

// Prefer the compressed representation unless the user opts into full RGBA.
inline bool precise_bc1(const char* mode) { return mode && std::strcmp(mode, "rgba") == 0; }
void transcode_bc1(const uint8_t block[8], uint8_t out[16]);  // to a block of ASTC 4x4
}
