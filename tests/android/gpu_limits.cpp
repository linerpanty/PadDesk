// Host test: c++ -std=c++20 tests/android/gpu_limits.cpp -o build/gpu_limits && build/gpu_limits
#include "../../driver/gpu/device_limits.hpp"

#include <cassert>
#include <limits>

using namespace gpu;

static void samplers() {
    SamplerCmd c{};
    c.filter = 0x55;  // D3D11_FILTER_ANISOTROPIC
    c.anisotropy = 8;
    SamplerLimits basic{false, false, 0.f, 2.f};
    assert(basic.anisotropy(c) == 0.f);
    assert(basic.address(5) == 3);  // MIRROR_ONCE falls back to CLAMP
    assert(basic.lod_bias(4.f) == 2.f);
    assert(basic.lod_bias(-4.f) == -2.f);
    assert(basic.lod_bias(-1.5f) == -1.5f);
    assert(basic.lod_bias(std::numeric_limits<float>::quiet_NaN()) == 0.f);

    SamplerLimits full{true, true, 16.f, 16.f};
    assert(full.anisotropy(c) == 8.f && full.lod_bias(4.f) == 4.f);
    for (u32 mode = 1; mode <= 5; ++mode) {
        assert(full.address(mode) == mode);
        if (mode != 5) assert(basic.address(mode) == mode);
    }
    c.filter = 0xd5;  // D3D11_FILTER_COMPARISON_ANISOTROPIC
    c.anisotropy = 32;
    assert(full.anisotropy(c) == 16.f);
    c.anisotropy = 0;
    assert(full.anisotropy(c) == 1.f);
    c.filter = 0x15;  // D3D11_FILTER_MIN_MAG_MIP_LINEAR
    assert(full.anisotropy(c) == 0.f);
}

static void instancing() {
    InstanceDivisors basic, some{16, false}, full{~0u, true};
    assert(!basic.supports(0) && basic.supports(1) && !basic.supports(2));
    assert(!some.supports(0) && some.supports(2));
    assert(some.supports(16) && !some.supports(17));
    assert(full.supports(0) && full.supports(1) && full.supports(~0u));
}

int main() {
    samplers();
    instancing();
    assert(viewport_count(0, true, 16) == 1);
    assert(viewport_count(8, false, 16) == 1);
    assert(viewport_count(8, true, 4) == 4);
    assert(viewport_count(8, true, 16) == 8);
    assert(viewport_count(32, true, 32) == 16);
}
