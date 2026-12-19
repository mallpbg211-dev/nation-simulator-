#pragma once

#include "ns/core/math_types.hpp"
#include "ns/country/country_types.hpp"

#include <cstddef>
#include <cstdint>

namespace ns::world
{

constexpr std::size_t kMaxRoads = 16;
constexpr std::size_t kMaxSidewalks = 24;
constexpr std::size_t kMaxBuildings = 48;
constexpr std::size_t kMaxLandmarks = 8;
constexpr std::size_t kRequiredLandmarks = 5;
constexpr std::size_t kMaxNpcs = 10;

enum class LandmarkKind : std::uint8_t
{
    Palace = 0,
    Parliament = 1,
    FinanceMinistry = 2,
    HealthMinistry = 3,
    EducationMinistry = 4,
};

enum class NpcRole : std::uint8_t
{
    Guard = 0,
    Citizen = 1,
};

struct FlatRectDef
{
    float x = 0.0f;
    float z = 0.0f;
    float w = 0.0f;
    float d = 0.0f;
    ns::country::RgbaColor color{};
};

struct BuildingDef
{
    float x = 0.0f;
    float z = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
    float d = 0.0f;
    ns::country::RgbaColor color{};
};

struct LandmarkDef
{
    char id[32]{};
    LandmarkKind kind = LandmarkKind::Palace;
    char label[40]{};
    char short_tag[8]{};
    float x = 0.0f;
    float z = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
    float d = 0.0f;
    float interact_x = 0.0f;
    float interact_z = 0.0f;
    float interact_radius = 6.0f;
    ns::country::RgbaColor color{};
};

struct NpcDef
{
    char name[32]{};
    NpcRole role = NpcRole::Citizen;
    float ax = 0.0f;
    float az = 0.0f;
    float bx = 0.0f;
    float bz = 0.0f;
    float speed_mps = 1.3f;
    ns::country::RgbaColor color{};
};

struct CityMapData
{
    int schema = 0;
    char city_id[32]{};
    char city_name[48]{};
    float half_extent_m = 58.0f;
    ns::country::RgbaColor ground_color{78, 106, 77, 255};
    ns::country::RgbaColor sky_color{107, 164, 217, 255};
    ns::country::RgbaColor fog_color{184, 207, 224, 255};
    float fog_start = 48.0f;
    float fog_end = 105.0f;

    ns::core::Vec3 player_spawn{0.0f, 0.0f, -20.5f};
    float player_spawn_yaw_deg = 180.0f;

    FlatRectDef roads[kMaxRoads]{};
    std::size_t road_count = 0;

    FlatRectDef sidewalks[kMaxSidewalks]{};
    std::size_t sidewalk_count = 0;

    BuildingDef buildings[kMaxBuildings]{};
    std::size_t building_count = 0;

    LandmarkDef landmarks[kMaxLandmarks]{};
    std::size_t landmark_count = 0;

    NpcDef npcs[kMaxNpcs]{};
    std::size_t npc_count = 0;
};

struct NpcRuntimeState
{
    ns::core::Vec3 pos{0.0f, 0.0f, 0.0f};
    float yaw_deg = 0.0f;
    bool moving_to_b = true;
    bool walking = true;
};

} // namespace ns::world
