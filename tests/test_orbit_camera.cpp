#include "ns/camera/orbit_camera.hpp"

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

void test_defaults_and_limits()
{
    ns::camera::OrbitCamera cam;
    const auto& cfg = cam.config();
    check(near(cfg.fov_deg, 60.0f), "FOV defaults to 60 deg");
    check(near(cfg.near_plane, 0.3f), "near plane defaults to 0.3 m");
    check(near(cfg.min_pitch_deg, -10.0f), "min pitch is -10 deg");
    check(near(cfg.max_pitch_deg, 60.0f), "max pitch is 60 deg");
    check(near(cam.desired_distance(), cfg.default_distance), "default zoom distance");

    // Extreme upward/downward pitch deltas must clamp strictly to [-10, 60].
    cam.apply_look_delta(0.0f, 10000.0f);
    check(near(cam.target_pitch_deg(), 60.0f), "pitch clamped at +60 deg");
    cam.apply_look_delta(0.0f, -10000.0f);
    check(near(cam.target_pitch_deg(), -10.0f), "pitch clamped at -10 deg");

    // Extreme zoom adjustments must clamp to [min_distance, max_distance].
    cam.adjust_zoom(-100.0f);
    for (int i = 0; i < 60; ++i)
    {
        cam.update(ns::core::Vec3{0.0f, 0.0f, 0.0f}, 0.033f);
    }
    check(near(cam.desired_distance(), cfg.min_distance, 0.05f), "zoom clamped at min_distance");

    cam.adjust_zoom(100.0f);
    for (int i = 0; i < 60; ++i)
    {
        cam.update(ns::core::Vec3{0.0f, 0.0f, 0.0f}, 0.033f);
    }
    check(near(cam.desired_distance(), cfg.max_distance, 0.05f), "zoom clamped at max_distance");
}

void test_smoothing_convergence()
{
    ns::camera::OrbitCamera cam;
    cam.reset(ns::core::Vec3{0.0f, 0.0f, 0.0f});
    cam.apply_look_delta(360.0f, 0.0f); // +90 deg yaw target

    // After a single small frame, current yaw moves toward target without snapping instantly.
    cam.update(ns::core::Vec3{0.0f, 0.0f, 0.0f}, 0.016f);
    check(cam.yaw_deg() > 0.0f && cam.yaw_deg() < cam.target_yaw_deg(),
          "yaw smoothly interpolates toward target");

    for (int i = 0; i < 90; ++i)
    {
        cam.update(ns::core::Vec3{0.0f, 0.0f, 0.0f}, 0.016f);
    }
    check(near(cam.yaw_deg(), cam.target_yaw_deg(), 0.2f), "yaw converges to target");
}

void test_spring_arm_floor_collision()
{
    ns::camera::OrbitCameraConfig cfg;
    cfg.floor_y = 0.0f;
    cfg.collision_clearance = 0.35f;
    cfg.pivot_height_offset = 1.35f;
    cfg.default_distance = 12.0f;
    cfg.initial_pitch_deg = -10.0f;

    ns::camera::OrbitCamera cam(cfg);
    cam.reset(ns::core::Vec3{0.0f, 0.0f, 0.0f});

    // At distance 12m and pitch -10 deg, unclamped y would be 1.35 + 12*sin(-10 deg) ~= -0.73m.
    // Spring arm must shorten so camera y >= floor_y + collision_clearance (0.35m).
    check(cam.floor_collided(), "spring arm detects floor collision");
    check(cam.effective_distance() < cam.desired_distance(),
          "spring arm shortens effective distance on floor hit");
    check(cam.position().y >= cfg.floor_y + cfg.collision_clearance - 1e-4f,
          "camera stays above floor clearance");
}

} // namespace

int main()
{
    test_defaults_and_limits();
    test_smoothing_convergence();
    test_spring_arm_floor_collision();

    if (g_failures != 0)
    {
        std::fprintf(stderr, "Orbit camera tests failed: %d failure(s)\n", g_failures);
        return 1;
    }

    std::printf("All Phase 2 Step 2 (Part A) orbit camera host tests passed.\n");
    return 0;
}
