// A pixel shader owns its own mapping. Another shader using the same mask
// for different semantics must get a different vertex shader variant.
#include "../../driver/umd/sm9.hpp"

#include <cassert>

using namespace sm9;

int main() {
    Links before;
    const u32 original = before.add(TexCoord, 8);
    assert(original != kNoLink);
    for (u32 usage : {Normal, Binormal, Tangent, BlendWeight}) {
        Links warm;
        for (u32 i = 0; i < 16; ++i) {
            const u32 r = warm.add(usage, i);
            assert(r != kNoLink && r != kFog && r != kSize);
            assert(warm.find(usage, i) == r);
            for (u32 j = 0; j < i; ++j) assert(warm.find(usage, j) != r);
        }
    }
    Links after;
    assert(after.add(TexCoord, 8) == original);
    assert(after.add(TexCoord, 8) == original);
    assert(after.find(TexCoord, 7) == kTexCoord + 7);
    assert(after.find(Position, 0) == 0);
    assert(after.find(Position, 1) == kNoLink);
    assert(after.find(PositionT, 0) == 0);
    assert(after.find(PositionT, 1) == kNoLink);
    assert(after.find(Fog, 0) == kFog);
    assert(after.find(PointSize, 0) == kSize);

    VertexKey a{}, b{};
    const u32 first = a.links.add(Normal, 0);
    const u32 second = a.links.add(TexCoord, 8);
    assert(b.links.add(TexCoord, 8) == first && b.links.add(Normal, 0) == second);
    assert(a.links.find(TexCoord, 8) == second && b.links.find(TexCoord, 8) == first);
    a.want = b.want = (1u << first) | (1u << second);
    assert((a < b) != (b < a));
    b.links = a.links;
    assert(!(a < b) && !(b < a));
}
