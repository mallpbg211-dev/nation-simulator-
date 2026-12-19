#pragma once

#include "ns/core/math_types.hpp"

namespace ns::camera
{

struct OrbitCameraConfig
{
    float fov_deg = 60.0f;
    float near_plane = 0.3f;
    float far_plane = 250.0f;

    float min_pitch_deg = -10.0f;
    float max_pitch_deg = 60.0f;
    float initial_yaw_deg = 0.0f;
    float initial_pitch_deg = 18.0f;

    float default_distance = 5.5f;
    float min_distance = 2.5f;
    float max_distance = 12.0f;

    float yaw_sensitivity_deg_per_px = 0.25f;
    float pitch_sensitivity_deg_per_px = 0.20f;
    float rotation_smoothing = 14.0f;
    float target_smoothing = 12.0f;
    float zoom_smoothing = 10.0f;

    float pivot_height_offset = 1.35f;
    float floor_y = 0.0f;
    float collision_clearance = 0.35f;
};

// Pure raylib-free third-person orbit camera with pitch clamping, exponential
// smoothing, zoom limits, and spring-arm collision against a flat floor.
// Convention: yaw=0 looks toward -Z, yaw=+90 looks toward +X; positive pitch orbits higher.
class OrbitCamera
{
public:
    explicit OrbitCamera(const OrbitCameraConfig& config = OrbitCameraConfig{});

    void reset(const ns::core::Vec3& follow_world_pos);
    void apply_look_delta(float delta_x_px, float delta_y_px);
    void adjust_zoom(float delta_distance);
    void update(const ns::core::Vec3& follow_world_pos, float dt_sec);

    const OrbitCameraConfig& config() const;
    const ns::core::Vec3& position() const;
    const ns::core::Vec3& target() const;

    float yaw_deg() const;
    float target_yaw_deg() const;
    float pitch_deg() const;
    float target_pitch_deg() const;
    float desired_distance() const;
    float effective_distance() const;
    bool floor_collided() const;

    ns::core::Vec3 forward_xz() const;
    ns::core::Vec3 right_xz() const;

private:
    OrbitCameraConfig config_{};
    bool initialized_ = false;

    float target_yaw_deg_ = 0.0f;
    float current_yaw_deg_ = 0.0f;
    float target_pitch_deg_ = 18.0f;
    float current_pitch_deg_ = 18.0f;
    float target_distance_ = 5.5f;
    float current_distance_ = 5.5f;
    float effective_distance_ = 5.5f;
    bool floor_collided_ = false;

    ns::core::Vec3 pivot_{};
    ns::core::Vec3 position_{};
};

} // namespace ns::camera
