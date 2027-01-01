// c++ -std=c++20 tests/android/gpu_cull.cpp driver/gpu/dxbc.cpp -o build/gpu_cull
// Optional output: build/gpu_cull build/cull.spv && spirv-val --target-env vulkan1.2 build/cull.spv
#include "../../driver/gpu/dxbc.hpp"
#include "../../driver/gpu/spirv.hpp"
#include <cassert>
#include <cstdio>

using dxbc::u32;

static int instructions(const std::vector<u32>& code, spv::Op op) {
    int n = 0;
    for (size_t i = 5; i < code.size(); i += code[i] >> 16) {
        assert(code[i] >> 16);
        n += (code[i] & 0xffff) == op;
    }
    return n;
}

// SV_ViewportArrayIndex and SV_RenderTargetArrayIndex share a PS input register.
// Falling back to viewport zero must not remove the layer or require MultiViewport.
static bool viewport_input(bool multiple) {
    const u32 ps[] = {0x50, 19, 0x04000864, 0x00101012, 0, 5, 0x04000864, 0x00101022, 0, 4,
                      0x03000065, 0x001020f2, 0, 0x05000036, 0x001020f2, 0, 0x00101046, 0, 0x0100003e};
    std::vector<u32> code;
    dxbc::Info info;
    std::string error;
    if (!dxbc::translate(ps, 19, {}, 1, code, info, error)) return false;
    bool capability = false, viewport = false, layer = false;
    for (size_t i = 5; i < code.size(); i += code[i] >> 16) {
        const u32 n = code[i] >> 16, op = code[i] & 0xffff;
        if (!n || i + n > code.size()) return false;
        if (op == spv::OpCapability && n == 2 && code[i + 1] == 57) capability = true;
        if (op == spv::OpDecorate && n == 4 && code[i + 2] == spv::BuiltIn) {
            viewport |= code[i + 3] == spv::BViewportIndex;
            layer |= code[i + 3] == spv::BLayer;
        }
    }
    return layer && capability == multiple && viewport == multiple;
}

int main(int argc, char** argv) {
    // VS 5.0 with position, clip in o1.x, cull in o1.yz, and o2 as an ordinary varying.
    const u32 vs[] = {0x10050, 18, 0x04000067, 0x001020f2, 0, 1, 0x04000067, 0x00102012, 1, 2,
                      0x04000067, 0x00102062, 1, 3, 0x03000065, 0x001020f2, 2, 0x0100003e};
    std::vector<u32> code;
    dxbc::Info v;
    std::string error;
    dxbc::clip_in_pixels(false, true);
    if (!dxbc::translate(vs, 18, {}, 0, code, v, error)) return 1;
    assert(v.position && v.clip[1] == 1 && v.cull[1] == 6 && v.outputs == 6);
    auto gs = dxbc::cull_triangles(v, 64);
    assert(instructions(gs, spv::OpFOrdLessThan) == 6);
    assert(instructions(gs, spv::OpLogicalAnd) == 4);
    assert(instructions(gs, spv::OpLogicalOr) == 1);
    assert(instructions(gs, spv::OpEmitVertex) == 3);
    assert(instructions(gs, spv::OpEndPrimitive) == 1);
    if (argc == 2) {
        FILE* out = std::fopen(argv[1], "wb");
        if (!out || std::fwrite(gs.data(), 4, gs.size(), out) != gs.size() || std::fclose(out)) return 1;
    }
    assert(dxbc::cull_triangles(v, 16).empty());
    v.layers = true;
    assert(dxbc::cull_triangles(v, 64).empty());
    v.layers = false;
    dxbc::clip_in_pixels(true, true);
    assert(!dxbc::cull_triangles(v, 64).empty());
    dxbc::clip_in_pixels(false, false);
    assert(dxbc::cull_triangles(v, 64).empty());
    dxbc::clip_in_pixels(false, true);
    v.cull[1] = 0;
    assert(dxbc::cull_triangles(v, 64).empty());
    v.cull[1] = 6;
    if (!viewport_input(true)) return 2;
    dxbc::one_viewport();
    if (!viewport_input(false)) return 3;
    dxbc::no_geometry();
    assert(dxbc::cull_triangles(v, 64).empty());
}
