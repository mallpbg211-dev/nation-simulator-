#pragma once

#include "ns/core/math_types.hpp"
#include "ns/sim/sim_types.hpp"

#include <cstddef>
#include <cstdint>

namespace ns::save
{

constexpr std::uint16_t kCurrentSaveFormatVersion = 1U;
constexpr std::uint16_t kCurrentGameVersion = 1U;
constexpr std::size_t kSaveHeaderBytes = 44U;
constexpr std::size_t kMaxSaveBufferBytes = 4096U;

struct SaveSnapshot
{
    std::uint32_t content_hash = 0U;
    std::uint64_t timestamp_unix = 0ULL;
    char country_id[8]{};
    std::uint32_t active_speed_index = 1U;
    std::uint32_t name_seed = 1U;
    char president_name[64]{};

    ns::core::Vec3 player_pos{0.0f, 0.0f, 0.0f};
    float player_yaw_deg = 180.0f;
    bool run_toggled = false;
    float cam_yaw_deg = 0.0f;
    float cam_pitch_deg = 18.0f;
    float cam_dist = 5.5f;

    ns::sim::SimRuntimeState sim{};
};

struct SaveHeaderSummary
{
    bool valid = false;
    bool from_backup = false;
    std::uint16_t format_version = 0U;
    std::uint32_t content_hash = 0U;
    std::uint64_t timestamp_unix = 0ULL;
    char country_id[8]{};
    float play_time_sec = 0.0f;
    std::uint32_t payload_crc32 = 0U;
};

struct SaveResult
{
    bool ok = false;
    bool used_backup = false;
    std::uint32_t payload_crc32 = 0U;
    char error[128]{};
};

} // namespace ns::save
