// Run the same GLSL front end that ships in pntgl.dll, without a Windows runtime.
#include "../../driver/glicd/glsl.hpp"

#include <cassert>
#include <string>

namespace {
glsl::Shader shader(glsl::Stage stage, int version, const char* source) {
    std::string code, error;
    assert(glsl::preprocess(source, {{"__VERSION__", std::to_string(version)}, {"GL_core_profile", "1"}}, &code, &error));
    auto part = glsl::translate(stage, version, code);
    assert(part.error.empty());
    return part;
}
}

int main() {
    using glsl::Stage;
    // Compute, a storage buffer, an image, and an empty-argument macro.
    auto c = shader(Stage::Compute, 430, R"(
        #version 430
        #define WIDTH() 8
        #define N(x) (x * 2)
        #if __VERSION__ >= 430
        layout(local_size_x=WIDTH(), local_size_y=2) in;
        #endif
        layout(std430, binding=1) buffer Sums { uint sum; };
        layout(r32ui, binding=0) writeonly uniform uimage2D to;
        shared uint part[N(WIDTH())];
        void main() {
            part[gl_LocalInvocationIndex] = gl_GlobalInvocationID.x;
            barrier();
            atomicAdd(sum, part[15u - gl_LocalInvocationIndex]);
            imageStore(to, ivec2(gl_GlobalInvocationID.xy), uvec4(gl_NumWorkGroups.x));
        }
    )");
    auto work = glsl::link_compute(c);
    assert(work.error.empty());
    assert(work.group[0] == 8 && work.group[1] == 2 && work.group[2] == 1);
    assert(work.buffers.size() == 1 && work.images.size() == 1 && work.written == 2);
    assert(work.compute.find("[numthreads(8, 2, 1)]") != std::string::npos);
    assert(work.compute.find("GroupMemoryBarrierWithGroupSync();") != std::string::npos);

    // Existing OpenGL 3.3 programs must still link without compute support.
    auto v = shader(Stage::Vertex, 330, R"(
        #version 330
        layout(location = 0) in vec2 p;
        out vec2 uv;
        void main() { uv = p; gl_Position = vec4(p, 0.0, 1.0); }
    )");
    auto f = shader(Stage::Fragment, 330, R"(
        #version 330
        in vec2 uv;
        out vec4 color;
        void main() { color = vec4(uv, 0.0, 1.0); }
    )");
    auto graphics = glsl::link(v, nullptr, f, {});
    assert(graphics.error.empty() && graphics.compute.empty());
    assert(!graphics.vertex.empty() && !graphics.fragment.empty());
    assert(graphics.attributes.size() == 1 && graphics.outputs.size() == 1);
}
