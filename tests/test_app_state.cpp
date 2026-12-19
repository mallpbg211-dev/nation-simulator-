#include "ns/core/app_state.hpp"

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

void test_rotation_and_dt_clamp()
{
    ns::core::Phase1AppState state;
    const float initial_yaw = state.cube_yaw_deg;

    // Excessive dt must clamp to kMaxFrameDeltaSec.
    ns::core::step_phase1_state(state, 2.5f);
    check(std::fabs(state.last_dt_sec - ns::core::kMaxFrameDeltaSec) < 1e-6f,
          "dt clamped to kMaxFrameDeltaSec");
    const float expected_yaw =
        initial_yaw + ns::core::kCubeYawSpeedDegPerSec * ns::core::kMaxFrameDeltaSec;
    check(std::fabs(state.cube_yaw_deg - expected_yaw) < 1e-4f,
          "yaw advances by clamped delta");

    // Negative dt clamps to 0.
    ns::core::step_phase1_state(state, -1.0f);
    check(state.last_dt_sec == 0.0f, "negative dt clamped to zero");
}

void test_pause_resume_lifecycle()
{
    ns::core::Phase1AppState state;
    ns::core::step_phase1_state(state, 0.02f);
    const float yaw_before_pause = state.cube_yaw_deg;

    check(ns::core::set_phase1_focus(state, false), "focus loss triggers pause transition");
    check(state.paused, "state marked paused");
    check(state.pause_count == 1U, "pause_count incremented");
    check(!ns::core::set_phase1_focus(state, false), "duplicate unfocused call ignored");

    ns::core::step_phase1_state(state, 0.05f);
    check(state.cube_yaw_deg == yaw_before_pause, "rotation frozen while paused");

    check(ns::core::set_phase1_focus(state, true), "focus gain triggers resume transition");
    check(!state.paused, "state marked active on resume");
    check(state.resume_count == 1U, "resume_count incremented");

    ns::core::step_phase1_state(state, 0.02f);
    check(state.cube_yaw_deg > yaw_before_pause, "rotation resumes after focus gain");
}

void test_storage_payload_roundtrip()
{
    char buf[ns::core::kStoragePayloadCapacity] = {};
    check(ns::core::format_storage_payload(42U, buf, sizeof(buf)), "payload formats");
    check(std::strcmp(buf, "NSIM_P1_RW|42") == 0, "payload string matches expected format");

    std::uint32_t parsed = 0;
    check(ns::core::parse_storage_payload(buf, parsed), "payload parses");
    check(parsed == 42U, "parsed counter matches");

    check(ns::core::parse_storage_payload("NSIM_P1_RW|7\n", parsed) && parsed == 7U,
          "payload with trailing newline parses");
    check(!ns::core::parse_storage_payload("BAD_PREFIX|1", parsed), "invalid prefix rejected");
    check(!ns::core::parse_storage_payload("NSIM_P1_RW|", parsed), "empty counter rejected");
    check(!ns::core::parse_storage_payload("NSIM_P1_RW|12x", parsed), "non-digit rejected");
}

} // namespace

int main()
{
    test_rotation_and_dt_clamp();
    test_pause_resume_lifecycle();
    test_storage_payload_roundtrip();

    if (g_failures != 0)
    {
        std::fprintf(stderr, "Host tests failed: %d failure(s)\n", g_failures);
        return 1;
    }

    std::printf("All Phase 1 core host tests passed.\n");
    return 0;
}
