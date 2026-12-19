#pragma once

#include "ns/core/math_types.hpp"

#include <cstdint>

namespace ns::character
{

enum class LocomotionState : std::uint8_t
{
    Idle = 0,
    Walk = 1,
    Run = 2
};

struct CharacterConfig
{
    float walk_speed_mps = 1.6f;
    float run_speed_mps = 4.0f;
    float turn_smoothing = 12.0f;
    float capsule_radius = 0.35f;
    float capsule_height = 1.75f;
    float floor_y = 0.0f;
    float arena_half_extent = 24.0f;
};

// Pure raylib-free third-person character movement controller on a flat floor.
// Movement is computed relative to camera_yaw_deg (0 deg = -Z, +90 deg = +X).
class PlayerController
{
public:
    explicit PlayerController(const CharacterConfig& config = CharacterConfig{});

    void reset(const ns::core::Vec3& spawn_pos = ns::core::Vec3{0.0f, 0.0f, 0.0f},
               float initial_facing_yaw_deg = 0.0f);
    void set_position(const ns::core::Vec3& pos);

    void update(float move_x,
                float move_y,
                bool run_enabled,
                float camera_yaw_deg,
                float dt_sec);

    const CharacterConfig& config() const;
    const ns::core::Vec3& position() const;
    const ns::core::Vec3& velocity() const;
    float facing_yaw_deg() const;
    float target_facing_yaw_deg() const;
    float current_speed_mps() const;
    LocomotionState locomotion_state() const;

private:
    CharacterConfig config_{};
    ns::core::Vec3 position_{};
    ns::core::Vec3 velocity_{};
    float facing_yaw_deg_ = 0.0f;
    float target_facing_yaw_deg_ = 0.0f;
    float current_speed_mps_ = 0.0f;
    LocomotionState locomotion_state_ = LocomotionState::Idle;
};

} // namespace ns::character
