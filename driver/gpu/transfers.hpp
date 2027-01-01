// Byte ranges for image transfers, including uploads decoded on the CPU.
#pragma once

#include "../common/protocol.hpp"

namespace gpu {

// Only the last compressed block may extend past the image. Vulkan takes
// the actual texel extent even when the source stores a complete block.
inline bool transfer_extent(u32 at, u32& extent, u32 limit, u32 block) {
    if (!extent || at >= limit || !block || at % block) return false;
    const u32 left = limit - at;
    if (extent < left) return extent % block == 0;
    if (extent != left && (extent % block || extent - left >= block)) return false;
    extent = left;
    return true;
}

// A staging subrectangle can start part way into its first row. The pitch is
// the stride to the next row or slice, not the number of bytes in the last one.
inline u64 transfer_bytes(const TransferCmd& k, u32 block, u32 bytes) {
    if (!k.w || !k.h || !k.d) return 0;
    const u64 rows = (u64(k.h) + block - 1) / block;
    const u64 row = (u64(k.w) + block - 1) / block * bytes;
    const u64 pitch = k.row_pitch ? k.row_pitch : row;
    const u64 slice = k.slice_pitch ? k.slice_pitch : pitch * rows;
    return slice * (k.d - 1) + pitch * (rows - 1) + row;
}

// Small decoded mip levels used to share a 256 KiB page on PadDesk. Keep
// that footprint when a pooled staging slab is not already available.
constexpr u64 kDecodedPage = 256u << 10;
inline u64 decoded_capacity(u64 size) {
    return size <= kDecodedPage / 4 ? kDecodedPage : size;
}

// A submission owns each slice until its fence signals. Leave both positions
// unchanged on failure, including when the padded end would overflow.
inline bool reserve_staging(u64& used, u64 capacity, u64 bytes, u64 alignment, u64& offset) {
    if (!alignment || (alignment & (alignment - 1)) || used > capacity || bytes > capacity - used) return false;
    const u64 padding = (0 - used) & (alignment - 1);
    if (padding > capacity - used - bytes) return false;
    offset = used + padding;
    used = offset + bytes;
    return true;
}

}  // namespace gpu
