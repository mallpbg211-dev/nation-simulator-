#include "ns/character/player_controller.hpp"

#include <cmath>

namespace ns::character
{

namespace
{

constexpr float kPi = 3.14159265358979323846f;
constexpr float kDegToRad = kPi / 180.0f;
constexpr float kRadToDeg = 180.0f / kPi;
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

PlayerController::PlayerController(const CharacterConfig& config)
    : config_(config)
{
    reset(ns::core::Vec3{0.0f, config_.floor_y, 0.0f}, 0.0f);
}

void PlayerController::reset(const ns::core::Vec3& spawn_pos, float initial_facing_yaw_deg)
{
    position_ = ns::core::Vec3{
        clamp_float(spawn_pos.x, -config_.arena_half_extent, config_.arena_half_extent),
        config_.floor_y,
        clamp_float(spawn_pos.z, -config_.arena_half_extent, config_.arena_half_extent)
    };
    velocity_ = ns::core::Vec3{0.0f, 0.0f, 0.0f};
    facing_yaw_deg_ = wrap_360(initial_facing_yaw_deg);
    target_facing_yaw_deg_ = facing_yaw_deg_;
    current_speed_mps_ = 0.0f;
    locomotion_state_ = LocomotionState::Idle;
}

void PlayerController::set_position(const ns::core::Vec3& pos)
{
    position_ = ns::core::Vec3{
        clamp_float(pos.x, -config_.arena_half_extent, config_.arena_half_extent),
        config_.floor_y,
        clamp_float(pos.z, -config_.arena_half_extent, config_.arena_half_extent)
    };
}

void PlayerController::update(float move_x,
                              float move_y,
                              bool run_enabled,
                              float camera_yaw_deg,
                              float dt_sec)
{
    const float clamped_dt = clamp_float(dt_sec, 0.0f, kMaxDeltaSec);

    float mag = std::sqrt(move_x * move_x + move_y * move_y);
    float norm_x = move_x;
    float norm_y = move_y;
    if (mag > 1.0f)
    {
        norm_x /= mag;
        norm_y /= mag;
        mag = 1.0f;
    }

    const float cam_rad = camera_yaw_deg * kDegToRad;
    const float fwd_x = std::sin(cam_rad);
    const float fwd_z = -std::cos(cam_rad);
    const float right_x = std::cos(cam_rad);
    const float right_z = std::sin(cam_rad);

    const float wish_x = right_x * norm_x + fwd_x * norm_y;
    const float wish_z = right_z * norm_x + fwd_z * norm_y;
    const float wish_len = std::sqrt(wish_x * wish_x + wish_z * wish_z);

    if (wish_len > 1e-4f)
    {
        const float dir_x = wish_x / wish_len;
        const float dir_z = wish_z / wish_len;

        const float max_speed = run_enabled ? config_.run_speed_mps : config_.walk_speed_mps;
        current_speed_mps_ = max_speed * mag;
        velocity_ = ns::core::Vec3{dir_x * current_speed_mps_, 0.0f, dir_z * current_speed_mps_};

        position_.x = clamp_float(position_.x + velocity_.x * clamped_dt,
                                  -config_.arena_half_extent,
                                  config_.arena_half_extent);
        position_.z = clamp_float(position_.z + velocity_.z * clamped_dt,
                                  -config_.arena_half_extent,
                                  config_.arena_half_extent);
        position_.y = config_.floor_y;

        locomotion_state_ = run_enabled ? LocomotionState::Run : LocomotionState::Walk;

        target_facing_yaw_deg_ = wrap_360(std::atan2(dir_x, -dir_z) * kRadToDeg);
        const float turn_a = exp_alpha(config_.turn_smoothing, clamped_dt);
        const float yaw_diff = wrap_180(target_facing_yaw_deg_ - facing_yaw_deg_);
        facing_yaw_deg_ = wrap_360(facing_yaw_deg_ + yaw_diff * turn_a);
    }
    else
    {
        velocity_ = ns::core::Vec3{0.0f, 0.0f, 0.0f};
        position_.y = config_.floor_y;
        current_speed_mps_ = 0.0f;
        locomotion_state_ = LocomotionState::Idle;
    }
}

const CharacterConfig& PlayerController::config() const
{
    return config_;
}

const ns::core::Vec3& PlayerController::position() const
{
    return position_;
}

const ns::core::Vec3& PlayerController::velocity() const
{
    return velocity_;
}

float PlayerController::facing_yaw_deg() const
{
    return facing_yaw_deg_;
}

float PlayerController::target_facing_yaw_deg() const
{
    return target_facing_yaw_deg_;
}

float PlayerController::current_speed_mps() const
{
    return current_speed_mps_;
}

LocomotionState PlayerController::locomotion_state() const
{
    return locomotion_state_;
}

} // namespace ns::character
