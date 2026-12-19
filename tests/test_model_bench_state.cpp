#include "ns/core/model_bench_state.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace
{

int g_failures = 0;

void check(bool condition, const char* name)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", name);
        ++g_failures;
    }
}

bool near(float a, float b, float eps = 1e-4f)
{
    return std::fabs(a - b) <= eps;
}

void test_instance_count_steps_and_clamp()
{
    ns::core::ModelBenchmarkState state;
    check(state.instance_count == 1, "initial instance count is 1");

    ns::core::step_bench_instance_count(state, -1);
    check(state.instance_count == 1, "instance count clamps at lower bound 1");

    ns::core::step_bench_instance_count(state, +1);
    check(state.instance_count == 5, "step up 1 -> 5");
    ns::core::step_bench_instance_count(state, +1);
    check(state.instance_count == 10, "step up 5 -> 10");
    ns::core::step_bench_instance_count(state, +1);
    check(state.instance_count == 20, "step up 10 -> 20");
    ns::core::step_bench_instance_count(state, +1);
    check(state.instance_count == 20, "instance count clamps at upper bound 20");

    ns::core::step_bench_instance_count(state, -1);
    check(state.instance_count == 10, "step down 20 -> 10");
    ns::core::step_bench_instance_count(state, -1);
    check(state.instance_count == 5, "step down 10 -> 5");
    ns::core::step_bench_instance_count(state, -1);
    check(state.instance_count == 1, "step down 5 -> 1");
}

void test_clip_toggle_and_labels()
{
    ns::core::ModelBenchmarkState state;
    check(std::strcmp(ns::core::anim_clip_label(state.clip), "idle") == 0,
          "default clip label is idle");

    ns::core::toggle_bench_anim_clip(state);
    check(state.clip == ns::core::BenchAnimClip::Walk, "toggles to Walk");
    check(std::strcmp(ns::core::anim_clip_label(state.clip), "walk") == 0,
          "walk clip label is walk");

    ns::core::toggle_bench_anim_clip(state);
    check(state.clip == ns::core::BenchAnimClip::Idle, "toggles back to Idle");

    check(std::strcmp(ns::core::model_format_label(ns::core::BenchModelFormat::Glb), "GLB") == 0,
          "GLB label");
    check(std::strcmp(ns::core::model_format_label(ns::core::BenchModelFormat::Iqm), "IQM") == 0,
          "IQM label");
    check(std::strcmp(ns::core::model_asset_path(ns::core::BenchModelFormat::Glb),
                      "test_models/humanoid_test.glb") == 0,
          "GLB asset path matches APK assets/");
    check(std::strcmp(ns::core::model_asset_path(ns::core::BenchModelFormat::Iqm),
                      "test_models/humanoid_test.iqm") == 0,
          "IQM asset path matches APK assets/");
}

void test_load_result_recording_and_grid_positions()
{
    ns::core::ModelBenchmarkState state;
    ns::core::set_bench_load_result(
        state, ns::core::BenchModelFormat::Iqm, false, 4.25, 0, 0, 0, 0, 0, "LoadModel failed");
    check(state.load_attempted && !state.load_succeeded, "records failed load");
    check(std::strcmp(state.error_msg, "LoadModel failed") == 0, "stores error message");

    ns::core::reset_bench_load_metrics(state);
    check(!state.load_attempted && state.format == ns::core::BenchModelFormat::None &&
              state.error_msg[0] == '\0',
          "reset clears metrics and error");

    const ns::core::Vec3 single = ns::core::compute_bench_instance_position(0, 1);
    check(near(single.x, 0.0f) && near(single.y, 0.0f) && near(single.z, -3.0f),
          "single model positioned at (0, 0, -3)");

    // Check 20 instances have distinct (x, z) positions and stay on flat floor y=0
    for (int i = 0; i < 20; ++i)
    {
        const ns::core::Vec3 pi = ns::core::compute_bench_instance_position(i, 20);
        check(near(pi.y, 0.0f), "grid instances rest on floor y=0");
        for (int j = i + 1; j < 20; ++j)
        {
            const ns::core::Vec3 pj = ns::core::compute_bench_instance_position(j, 20);
            const float dist_sq = (pi.x - pj.x) * (pi.x - pj.x) + (pi.z - pj.z) * (pi.z - pj.z);
            check(dist_sq > 1.0f, "no two grid instances overlap");
        }
    }
}

} // namespace

int main()
{
    test_instance_count_steps_and_clamp();
    test_clip_toggle_and_labels();
    test_load_result_recording_and_grid_positions();

    if (g_failures != 0)
    {
        std::fprintf(stderr, "ModelBenchmarkState tests failed: %d failure(s)\n", g_failures);
        return 1;
    }

    std::printf("All Phase 2 Step 4 model benchmark host tests passed.\n");
    return 0;
}
