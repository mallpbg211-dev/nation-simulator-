#pragma once

#include "ns/core/math_types.hpp"

#include <cstdint>

namespace ns::core
{

enum class BenchModelFormat : std::uint8_t
{
    None = 0,
    Glb = 1,
    Iqm = 2
};

enum class BenchAnimClip : std::uint8_t
{
    Idle = 0,
    Walk = 1
};

struct ModelBenchmarkState
{
    bool active = false;
    BenchModelFormat format = BenchModelFormat::None;
    BenchAnimClip clip = BenchAnimClip::Idle;

    // Steps through {1, 5, 10, 20} to test CPU skinning cost at ES2.
    int instance_count = 1;

    bool load_attempted = false;
    bool load_succeeded = false;
    double load_time_ms = 0.0;

    int mesh_count = 0;
    int vertex_count = 0;
    int triangle_count = 0;
    int bone_count = 0;
    int anim_count = 0;
    int current_anim_frames = 0;

    char error_msg[128]{};
};

const char* model_format_label(BenchModelFormat fmt);
const char* model_asset_path(BenchModelFormat fmt);
const char* anim_clip_label(BenchAnimClip clip);

void step_bench_instance_count(ModelBenchmarkState& state, int delta);
void toggle_bench_anim_clip(ModelBenchmarkState& state);
void set_bench_load_result(ModelBenchmarkState& state,
                           BenchModelFormat fmt,
                           bool ok,
                           double load_ms,
                           int meshes,
                           int vertices,
                           int triangles,
                           int bones,
                           int anims,
                           const char* error_text);
void reset_bench_load_metrics(ModelBenchmarkState& state);

// Returns world position for instance `index` in [0, total_count) arranged on a grid
// centered forward of origin so all 1/5/10/20 models are visible together.
Vec3 compute_bench_instance_position(int index, int total_count);

} // namespace ns::core
