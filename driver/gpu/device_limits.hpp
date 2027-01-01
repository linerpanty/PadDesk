// Map Direct3D requests to the features enabled on the Vulkan device.
#pragma once

#include <algorithm>
#include <cmath>

#include "../common/protocol.hpp"

namespace gpu {

struct SamplerLimits {
    bool anisotropic = false, mirror_once = false;
    float max_anisotropy = 1, max_lod_bias = 0;

    // Zero means disabled. Keep the filter's linear sampling even in that case.
    float anisotropy(const SamplerCmd& c) const {
        return anisotropic && (c.filter & 0x40) ? std::clamp(float(c.anisotropy), 1.f, max_anisotropy) : 0.f;
    }
    u32 address(u32 mode) const {
        mode %= 6;
        // MIRROR_ONCE is CLAMP for nonnegative coordinates.
        return mode == 5 && !mirror_once ? 3 : mode;
    }
    float lod_bias(float bias) const {
        return std::isnan(bias) ? 0.f : std::clamp(bias, -max_lod_bias, max_lod_bias);
    }
};

struct InstanceDivisors {
    u32 max_step = 1;
    bool zero = false;
    bool supports(u32 step) const { return step ? step <= max_step : zero; }
};

inline u32 viewport_count(u32 requested, bool multi, u32 limit) {
    return multi ? std::clamp(requested, 1u, std::min(16u, limit)) : 1u;
}

}  // namespace gpu
