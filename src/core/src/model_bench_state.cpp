#include "ns/core/model_bench_state.hpp"

#include <cstdio>

namespace ns::core
{

namespace
{

constexpr int kCountSteps[] = {1, 5, 10, 20};
constexpr int kNumCountSteps = 4;

int find_step_index(int count)
{
    for (int i = 0; i < kNumCountSteps; ++i)
    {
        if (kCountSteps[i] == count)
        {
            return i;
        }
    }
    return 0;
}

} // namespace

const char* model_format_label(BenchModelFormat fmt)
{
    switch (fmt)
    {
        case BenchModelFormat::None:
            return "NONE";
        case BenchModelFormat::Glb:
            return "GLB";
        case BenchModelFormat::Iqm:
            return "IQM";
    }
    return "NONE";
}

const char* model_asset_path(BenchModelFormat fmt)
{
    switch (fmt)
    {
        case BenchModelFormat::None:
            return "";
        case BenchModelFormat::Glb:
            return "test_models/humanoid_test.glb";
        case BenchModelFormat::Iqm:
            return "test_models/humanoid_test.iqm";
    }
    return "";
}

const char* anim_clip_label(BenchAnimClip clip)
{
    switch (clip)
    {
        case BenchAnimClip::Idle:
            return "idle";
        case BenchAnimClip::Walk:
            return "walk";
    }
    return "idle";
}

void step_bench_instance_count(ModelBenchmarkState& state, int delta)
{
    int idx = find_step_index(state.instance_count);
    if (delta > 0 && idx + 1 < kNumCountSteps)
    {
        ++idx;
    }
    else if (delta < 0 && idx > 0)
    {
        --idx;
    }
    state.instance_count = kCountSteps[idx];
}

void toggle_bench_anim_clip(ModelBenchmarkState& state)
{
    state.clip =
        (state.clip == BenchAnimClip::Idle) ? BenchAnimClip::Walk : BenchAnimClip::Idle;
}

void set_bench_load_result(ModelBenchmarkState& state,
                           BenchModelFormat fmt,
                           bool ok,
                           double load_ms,
                           int meshes,
                           int vertices,
                           int triangles,
                           int bones,
                           int anims,
                           const char* error_text)
{
    state.format = fmt;
    state.load_attempted = true;
    state.load_succeeded = ok;
    state.load_time_ms = load_ms;
    state.mesh_count = meshes;
    state.vertex_count = vertices;
    state.triangle_count = triangles;
    state.bone_count = bones;
    state.anim_count = anims;
    state.current_anim_frames = 0;

    if (error_text != nullptr && error_text[0] != '\0')
    {
        std::snprintf(state.error_msg, sizeof(state.error_msg), "%s", error_text);
    }
    else
    {
        state.error_msg[0] = '\0';
    }
}

void reset_bench_load_metrics(ModelBenchmarkState& state)
{
    state.format = BenchModelFormat::None;
    state.load_attempted = false;
    state.load_succeeded = false;
    state.load_time_ms = 0.0;
    state.mesh_count = 0;
    state.vertex_count = 0;
    state.triangle_count = 0;
    state.bone_count = 0;
    state.anim_count = 0;
    state.current_anim_frames = 0;
    state.error_msg[0] = '\0';
}

Vec3 compute_bench_instance_position(int index, int total_count)
{
    if (total_count <= 1 || index < 0)
    {
        return Vec3{0.0f, 0.0f, -3.0f};
    }

    const int cols = (total_count <= 5) ? total_count : 5;
    const int row = index / cols;
    const int col = index % cols;
    const int items_in_row =
        ((row + 1) * cols <= total_count) ? cols : (total_count - row * cols);

    constexpr float kSpacingX = 1.35f;
    constexpr float kSpacingZ = 1.60f;
    const float row_center_offset = 0.5f * static_cast<float>(items_in_row - 1);

    const float x = (static_cast<float>(col) - row_center_offset) * kSpacingX;
    const float z = -3.0f - static_cast<float>(row) * kSpacingZ;
    return Vec3{x, 0.0f, z};
}

} // namespace ns::core
