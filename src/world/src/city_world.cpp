#include "ns/world/city_world.hpp"

#include <algorithm>
#include <cmath>

namespace ns::world
{

namespace
{

constexpr float kRadToDeg = 57.2957795f;

void push_out_of_box_xz(ns::core::Vec3& pos,
                        float radius,
                        float box_cx,
                        float box_cz,
                        float box_w,
                        float box_d)
{
    const float half_w = box_w * 0.5f;
    const float half_d = box_d * 0.5f;

    const float closest_x = std::clamp(pos.x, box_cx - half_w, box_cx + half_w);
    const float closest_z = std::clamp(pos.z, box_cz - half_d, box_cz + half_d);
    const float dx = pos.x - closest_x;
    const float dz = pos.z - closest_z;
    const float dist_sq = dx * dx + dz * dz;

    if (dist_sq >= radius * radius)
    {
        return;
    }

    if (dist_sq > 1e-6f)
    {
        const float dist = std::sqrt(dist_sq);
        const float push = radius - dist;
        pos.x += (dx / dist) * push;
        pos.z += (dz / dist) * push;
        return;
    }

    // Center inside AABB: push toward nearest box face.
    const float pen_left = (pos.x - (box_cx - half_w)) + radius;
    const float pen_right = ((box_cx + half_w) - pos.x) + radius;
    const float pen_back = (pos.z - (box_cz - half_d)) + radius;
    const float pen_front = ((box_cz + half_d) - pos.z) + radius;

    float min_pen = pen_left;
    int axis = 0; // 0:-X, 1:+X, 2:-Z, 3:+Z
    if (pen_right < min_pen) { min_pen = pen_right; axis = 1; }
    if (pen_back < min_pen) { min_pen = pen_back; axis = 2; }
    if (pen_front < min_pen) { min_pen = pen_front; axis = 3; }

    if (axis == 0) pos.x = box_cx - half_w - radius;
    else if (axis == 1) pos.x = box_cx + half_w + radius;
    else if (axis == 2) pos.z = box_cz - half_d - radius;
    else pos.z = box_cz + half_d + radius;
}

float yaw_from_dir(float dx, float dz)
{
    // Forward direction at yaw=0 is -Z; yaw=+90 is +X.
    return std::atan2(dx, -dz) * kRadToDeg;
}

} // namespace

void CityWorld::reset(const CityMapData& map)
{
    map_ = map;
    for (std::size_t i = 0; i < map_.npc_count && i < kMaxNpcs; ++i)
    {
        const NpcDef& def = map_.npcs[i];
        NpcRuntimeState& st = npc_states_[i];
        st.pos = ns::core::Vec3{def.ax, 0.0f, def.az};
        st.moving_to_b = true;
        const float dx = def.bx - def.ax;
        const float dz = def.bz - def.az;
        const float len_sq = dx * dx + dz * dz;
        st.walking = (def.speed_mps > 0.05f && len_sq > 0.01f);
        st.yaw_deg = st.walking ? yaw_from_dir(dx, dz) : 180.0f;
    }
}

void CityWorld::resolve_player_collision(ns::core::Vec3& in_out_pos, float capsule_radius) const
{
    const float limit = std::max(5.0f, map_.half_extent_m - capsule_radius - 1.0f);
    in_out_pos.x = std::clamp(in_out_pos.x, -limit, limit);
    in_out_pos.z = std::clamp(in_out_pos.z, -limit, limit);

    for (std::size_t i = 0; i < map_.building_count; ++i)
    {
        const BuildingDef& b = map_.buildings[i];
        push_out_of_box_xz(in_out_pos, capsule_radius, b.x, b.z, b.w, b.d);
    }
    for (std::size_t i = 0; i < map_.landmark_count; ++i)
    {
        const LandmarkDef& lm = map_.landmarks[i];
        push_out_of_box_xz(in_out_pos, capsule_radius, lm.x, lm.z, lm.w, lm.d);
    }

    in_out_pos.x = std::clamp(in_out_pos.x, -limit, limit);
    in_out_pos.z = std::clamp(in_out_pos.z, -limit, limit);
}

int CityWorld::find_nearby_landmark(const ns::core::Vec3& player_pos) const
{
    int best_idx = -1;
    float best_dist_sq = 1e9f;
    for (std::size_t i = 0; i < map_.landmark_count; ++i)
    {
        const LandmarkDef& lm = map_.landmarks[i];
        const float dx = player_pos.x - lm.interact_x;
        const float dz = player_pos.z - lm.interact_z;
        const float dist_sq = dx * dx + dz * dz;
        if (dist_sq <= lm.interact_radius * lm.interact_radius && dist_sq < best_dist_sq)
        {
            best_dist_sq = dist_sq;
            best_idx = static_cast<int>(i);
        }
    }
    return best_idx;
}

void CityWorld::step_npcs(float dt_sec)
{
    if (dt_sec <= 0.0f)
    {
        return;
    }

    for (std::size_t i = 0; i < map_.npc_count && i < kMaxNpcs; ++i)
    {
        const NpcDef& def = map_.npcs[i];
        NpcRuntimeState& st = npc_states_[i];
        if (!st.walking)
        {
            continue;
        }

        const float tx = st.moving_to_b ? def.bx : def.ax;
        const float tz = st.moving_to_b ? def.bz : def.az;
        const float dx = tx - st.pos.x;
        const float dz = tz - st.pos.z;
        const float dist = std::sqrt(dx * dx + dz * dz);
        const float step = def.speed_mps * dt_sec;

        if (dist <= step || dist < 0.05f)
        {
            st.pos.x = tx;
            st.pos.z = tz;
            st.moving_to_b = !st.moving_to_b;
            const float ntx = st.moving_to_b ? def.bx : def.ax;
            const float ntz = st.moving_to_b ? def.bz : def.az;
            st.yaw_deg = yaw_from_dir(ntx - st.pos.x, ntz - st.pos.z);
        }
        else
        {
            st.pos.x += (dx / dist) * step;
            st.pos.z += (dz / dist) * step;
            st.yaw_deg = yaw_from_dir(dx, dz);
        }
    }
}

} // namespace ns::world
