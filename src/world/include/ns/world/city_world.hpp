#pragma once

#include "ns/core/math_types.hpp"
#include "ns/world/world_types.hpp"

namespace ns::world
{

class CityWorld
{
public:
    void reset(const CityMapData& map);

    const CityMapData& map() const { return map_; }
    const NpcRuntimeState* npc_states() const { return npc_states_; }

    // Clamps position inside playable bounds and pushes player capsule out of
    // buildings and landmark footprints on the XZ plane.
    void resolve_player_collision(ns::core::Vec3& in_out_pos, float capsule_radius) const;

    // Returns landmark index [0..landmark_count-1] if player is within interact_radius,
    // preferring the closest matching landmark; returns -1 if none is in range.
    int find_nearby_landmark(const ns::core::Vec3& player_pos) const;

    // Advances deterministic patrol movement for up to kMaxNpcs NPCs.
    void step_npcs(float dt_sec);

private:
    CityMapData map_{};
    NpcRuntimeState npc_states_[kMaxNpcs]{};
};

} // namespace ns::world
