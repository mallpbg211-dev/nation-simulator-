#pragma once

#include <cstddef>
#include <cstdint>

namespace ns::core
{

constexpr float kMaxFrameDeltaSec = 0.05f;
constexpr float kCubeYawSpeedDegPerSec = 45.0f;
constexpr float kCubePitchSpeedDegPerSec = 22.5f;
constexpr std::size_t kStoragePayloadCapacity = 64;

enum class StorageTestStatus
{
    NotRun,
    Passed,
    Failed
};

struct Phase1AppState
{
    float cube_yaw_deg = 0.0f;
    float cube_pitch_deg = 15.0f;
    float elapsed_active_sec = 0.0f;
    float last_dt_sec = 0.0f;
    bool paused = false;
    std::uint32_t pause_count = 0;
    std::uint32_t resume_count = 0;
    StorageTestStatus storage_status = StorageTestStatus::NotRun;
    std::uint32_t storage_counter = 0;
};

// Advances rotation state when active; clamps raw_dt_sec to kMaxFrameDeltaSec.
void step_phase1_state(Phase1AppState& state, float raw_dt_sec);

// Updates pause/resume counters on focus transitions. Returns true if state changed.
bool set_phase1_focus(Phase1AppState& state, bool focused);

// Formats a deterministic Phase 1 storage test payload into out_buf.
bool format_storage_payload(std::uint32_t counter, char* out_buf, std::size_t out_capacity);

// Parses and validates a Phase 1 storage test payload, extracting counter.
bool parse_storage_payload(const char* text, std::uint32_t& out_counter);

} // namespace ns::core
