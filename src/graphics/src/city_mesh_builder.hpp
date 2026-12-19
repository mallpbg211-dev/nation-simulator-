#pragma once

#include "ns/character/player_controller.hpp"
#include "ns/country/country_types.hpp"
#include "ns/world/city_world.hpp"

#include <raylib.h>

namespace ns::graphics
{

struct FrameRenderStats
{
    int draw_calls = 0;
    int triangles = 0;
};

struct CityRenderResources
{
    bool meshes_ready = false;
    Model terrain_model{};
    Model blocks_model{};
    int terrain_tris = 0;
    int blocks_tris = 0;

    bool chars_loaded = false;
    Model president_model{};
    ModelAnimation* president_anims = nullptr;
    int president_anim_count = 0;
    int pres_idle_idx = 0;
    int pres_walk_idx = 0;

    Model npc_model{};
    ModelAnimation* npc_anims = nullptr;
    int npc_anim_count = 0;
    int npc_idle_idx = 0;
    int npc_walk_idx = 0;

    Texture2D white_tex{};
    double anim_time_sec = 0.0;
};

// Restores a 1x1 white diffuse texture if any material slot has texture.id == 0
// (fixes LoadIQM overwriting LoadMaterialDefault's white texture when material == "").
void ensure_model_diffuse_textures(Model& model, Texture2D fallback_white_tex);

void init_city_render_resources(CityRenderResources& res);
bool rebuild_city_static_meshes(CityRenderResources& res, const ns::world::CityMapData& city);
void unload_city_render_resources(CityRenderResources& res);

void render_city_world_3d(CityRenderResources& res,
                          const ns::world::CityWorld& world,
                          const ns::character::PlayerController& player,
                          const ns::country::CountryData* country,
                          int nearby_landmark_idx,
                          bool interact_down,
                          float sim_dt,
                          bool paused,
                          FrameRenderStats& out_stats);

void draw_landmark_screen_labels(const ns::world::CityMapData& city,
                                 const Camera3D& camera,
                                 int nearby_landmark_idx,
                                 int screen_w,
                                 int screen_h);

} // namespace ns::graphics
