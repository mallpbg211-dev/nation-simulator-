#include "ns/character/player_controller.hpp"

#include <cmath>
#include <cstdio>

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

bool near(float a, float b, float eps = 1e-3f)
{
    return std::fabs(a - b) <= eps;
}

void test_walk_and_run_speeds()
{
    ns::character::PlayerController player;
    const auto& cfg = player.config();
    check(near(cfg.walk_speed_mps, 1.6f), "walk speed is 1.6 m/s");
    check(near(cfg.run_speed_mps, 4.0f), "run speed is 4.0 m/s");

    // Walk forward for 1.0s (in 0.05s steps) with camera yaw=0 (-Z).
    for (int i = 0; i < 20; ++i)
    {
        player.update(0.0f, 1.0f, false, 0.0f, 0.05f);
    }
    check(player.locomotion_state() == ns::character::LocomotionState::Walk,
          "locomotion state is Walk");
    check(near(player.current_speed_mps(), 1.6f), "current speed matches 1.6 m/s");
    check(near(player.position().x, 0.0f) && near(player.position().z, -1.6f),
          "walk moves 1.6 m along -Z when camera yaw=0");
    check(near(player.position().y, 0.0f), "character stands on flat floor y=0");

    // Run forward for 1.0s -> additional 4.0 m along -Z (total -5.6 m).
    for (int i = 0; i < 20; ++i)
    {
        player.update(0.0f, 1.0f, true, 0.0f, 0.05f);
    }
    check(player.locomotion_state() == ns::character::LocomotionState::Run,
          "locomotion state is Run");
    check(near(player.current_speed_mps(), 4.0f), "current speed matches 4.0 m/s");
    check(near(player.position().z, -5.6f), "run moves 4.0 m/s");
}

void test_camera_relative_movement()
{
    ns::character::PlayerController player;

    // Camera rotated +90 deg (looking toward +X): joystick forward (move_y = +1) moves +X.
    player.update(0.0f, 1.0f, false, 90.0f, 0.1f);
    check(player.position().x > 0.15f && near(player.position().z, 0.0f),
          "joystick up moves +X when camera yaw is +90 deg");

    // Camera at 180 deg (looking toward +Z): joystick right (move_x = +1) moves -X.
    player.reset();
    player.update(1.0f, 0.0f, false, 180.0f, 0.1f);
    check(player.position().x < -0.15f && near(player.position().z, 0.0f),
          "joystick right moves -X when camera yaw is 180 deg");
}

void test_facing_smoothing_shortest_arc()
{
    ns::character::PlayerController player;
    player.reset(ns::core::Vec3{0.0f, 0.0f, 0.0f}, 350.0f);

    // Move toward +X/+Z slight right (~10 deg target yaw): shortest arc from 350 -> 10
    // crosses 360/0 (+20 deg), NOT backwards through 180 (-340 deg).
    const float rad_10 = 10.0f * 3.14159265f / 180.0f;
    player.update(std::sin(rad_10), std::cos(rad_10), false, 0.0f, 0.02f);

    const float yaw = player.facing_yaw_deg();
    check(yaw > 350.0f || yaw < 15.0f,
          "facing rotates along shortest arc across 0/360 boundary");

    for (int i = 0; i < 60; ++i)
    {
        player.update(std::sin(rad_10), std::cos(rad_10), false, 0.0f, 0.02f);
    }
    check(near(player.facing_yaw_deg(), 10.0f, 0.5f),
          "facing converges smoothly to target direction");
}

} // namespace

int main()
{
    test_walk_and_run_speeds();
    test_camera_relative_movement();
    test_facing_smoothing_shortest_arc();

    if (g_failures != 0)
    {
        std::fprintf(stderr, "Player controller tests failed: %d failure(s)\n", g_failures);
        return 1;
    }

    std::printf("All Phase 2 Step 3 (Part B) player controller host tests passed.\n");
    return 0;
}
