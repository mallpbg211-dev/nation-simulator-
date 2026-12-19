#include "ns/camera/orbit_camera.hpp"

#include <algorithm>
#include <cmath>

namespace ns::camera
{

namespace
{

constexpr float kPi = 3.14159265358979323846f;
constexpr float kDegToRad = kPi / 180.0f;
constexpr float kMaxDeltaSec = 0.1f;

float clamp_float(float v, float lo, float hi)
{
    if (v < lo)
    {
        return lo;
    }
    if (v > hi)
    {
        return hi;
    }
    return v;
}

float wrap_180(float deg)
{
    float wrapped = std::fmod(deg + 180.0f, 360.0f);
    if (wrapped < 0.0f)
    {
        wrapped += 360.0f;
    }
    return wrapped - 180.0f;
}

float wrap_360(float deg)
{
    float wrapped = std::fmod(deg, 360.0f);
    if (wrapped < 0.0f)
    {
        wrapped += 360.0f;
    }
    return wrapped;
}

float exp_alpha(float rate, float dt_sec)
{
    if (dt_sec <= 0.0f)
    {
        return 0.0f;
    }
    if (rate <= 0.0f)
    {
        return 1.0f;
    }
    return 1.0f - std::exp(-rate * dt_sec);
}

} // namespace

OrbitCamera::OrbitCamera(const OrbitCameraConfig& config)
    : config_(config)
    , target_yaw_deg_(wrap_360(config.initial_yaw_deg))
    , current_yaw_deg_(wrap_360(config.initial_yaw_deg))
    , target_pitch_deg_(clamp_float(config.initial_pitch_deg, config.min_pitch_deg, config.max_pitch_deg))
    , current_pitch_deg_(target_pitch_deg_)
    , target_distance_(clamp_float(config.default_distance, config.min_distance, config.max_distance))
    , current_distance_(target_distance_)
    , effective_distance_(target_distance_)
{
    reset(ns::core::Vec3{0.0f, 0.0f, 0.0f});
}

void OrbitCamera::reset(const ns::core::Vec3& follow_world_pos)
{
    initialized_ = true;
    target_yaw_deg_ = wrap_360(config_.initial_yaw_deg);
    current_yaw_deg_ = target_yaw_deg_;
    target_pitch_deg_ =
        clamp_float(config_.initial_pitch_deg, config_.min_pitch_deg, config_.max_pitch_deg);
    current_pitch_deg_ = target_pitch_deg_;
    target_distance_ =
        clamp_float(config_.default_distance, config_.min_distance, config_.max_distance);
    current_distance_ = target_distance_;

    pivot_ = ns::core::Vec3{
        follow_world_pos.x,
        follow_world_pos.y + config_.pivot_height_offset,
        follow_world_pos.z
    };
    update(follow_world_pos, 0.0f);
}

void OrbitCamera::apply_look_delta(float delta_x_px, float delta_y_px)
{
    target_yaw_deg_ = wrap_360(target_yaw_deg_ + delta_x_px * config_.yaw_sensitivity_deg_per_px);
    target_pitch_deg_ = clamp_float(
        target_pitch_deg_ + delta_y_px * config_.pitch_sensitivity_deg_per_px,
        config_.min_pitch_deg,
        config_.max_pitch_deg);
}

void OrbitCamera::adjust_zoom(float delta_distance)
{
    target_distance_ = clamp_float(
        target_distance_ + delta_distance,
        config_.min_distance,
        config_.max_distance);
}

void OrbitCamera::update(const ns::core::Vec3& follow_world_pos, float dt_sec)
{
    const float clamped_dt = clamp_float(dt_sec, 0.0f, kMaxDeltaSec);

    const ns::core::Vec3 desired_pivot{
        follow_world_pos.x,
        follow_world_pos.y + config_.pivot_height_offset,
        follow_world_pos.z
    };

    if (!initialized_)
    {
        initialized_ = true;
        pivot_ = desired_pivot;
        current_yaw_deg_ = target_yaw_deg_;
        current_pitch_deg_ = target_pitch_deg_;
        current_distance_ = target_distance_;
    }
    else if (clamped_dt > 0.0f)
    {
        const float rot_a = exp_alpha(config_.rotation_smoothing, clamped_dt);
        const float tgt_a = exp_alpha(config_.target_smoothing, clamped_dt);
        const float zoom_a = exp_alpha(config_.zoom_smoothing, clamped_dt);

        const float yaw_diff = wrap_180(target_yaw_deg_ - current_yaw_deg_);
        current_yaw_deg_ = wrap_360(current_yaw_deg_ + yaw_diff * rot_a);
        current_pitch_deg_ = clamp_float(
            current_pitch_deg_ + (target_pitch_deg_ - current_pitch_deg_) * rot_a,
            config_.min_pitch_deg,
            config_.max_pitch_deg);
        current_distance_ = clamp_float(
            current_distance_ + (target_distance_ - current_distance_) * zoom_a,
            config_.min_distance,
            config_.max_distance);

        pivot_.x += (desired_pivot.x - pivot_.x) * tgt_a;
        pivot_.y += (desired_pivot.y - pivot_.y) * tgt_a;
        pivot_.z += (desired_pivot.z - pivot_.z) * tgt_a;
    }

    const float yaw_rad = current_yaw_deg_ * kDegToRad;
    const float pitch_rad = current_pitch_deg_ * kDegToRad;

    const float fwd_x = std::sin(yaw_rad);
    const float fwd_z = -std::cos(yaw_rad);
    const float cos_pitch = std::cos(pitch_rad);
    const float sin_pitch = std::sin(pitch_rad);

    const float horiz_dist = cos_pitch * current_distance_;
    const float vert_offset = sin_pitch * current_distance_;

    const ns::core::Vec3 desired_pos{
        pivot_.x - fwd_x * horiz_dist,
        pivot_.y + vert_offset,
        pivot_.z - fwd_z * horiz_dist
    };

    const float min_cam_y = config_.floor_y + config_.collision_clearance;
    if (desired_pos.y < min_cam_y && pivot_.y > min_cam_y)
    {
        const float denom = pivot_.y - desired_pos.y;
        const float raw_t = denom > 1e-5f ? (pivot_.y - min_cam_y) / denom : 1.0f;
        const float t = clamp_float(raw_t, 0.15f, 1.0f);

        effective_distance_ = current_distance_ * t;
        position_ = ns::core::Vec3{
            pivot_.x + (desired_pos.x - pivot_.x) * t,
            std::max(min_cam_y, pivot_.y + (desired_pos.y - pivot_.y) * t),
            pivot_.z + (desired_pos.z - pivot_.z) * t
        };
        floor_collided_ = true;
    }
    else
    {
        effective_distance_ = current_distance_;
        position_ = desired_pos;
        if (position_.y < min_cam_y)
        {
            position_.y = min_cam_y;
            floor_collided_ = true;
        }
        else
        {
            floor_collided_ = false;
        }
    }
}

const OrbitCameraConfig& OrbitCamera::config() const
{
    return config_;
}

const ns::core::Vec3& OrbitCamera::position() const
{
    return position_;
}

const ns::core::Vec3& OrbitCamera::target() const
{
    return pivot_;
}

float OrbitCamera::yaw_deg() const
{
    return current_yaw_deg_;
}

float OrbitCamera::target_yaw_deg() const
{
    return target_yaw_deg_;
}

float OrbitCamera::pitch_deg() const
{
    return current_pitch_deg_;
}

float OrbitCamera::target_pitch_deg() const
{
    return target_pitch_deg_;
}

float OrbitCamera::desired_distance() const
{
    return current_distance_;
}

float OrbitCamera::effective_distance() const
{
    return effective_distance_;
}

bool OrbitCamera::floor_collided() const
{
    return floor_collided_;
}

ns::core::Vec3 OrbitCamera::forward_xz() const
{
    const float yaw_rad = current_yaw_deg_ * kDegToRad;
    return ns::core::Vec3{std::sin(yaw_rad), 0.0f, -std::cos(yaw_rad)};
}

ns::core::Vec3 OrbitCamera::right_xz() const
{
    const float yaw_rad = current_yaw_deg_ * kDegToRad;
    return ns::core::Vec3{std::cos(yaw_rad), 0.0f, std::sin(yaw_rad)};
}

} // namespace ns::camera
