#include "city_mesh_builder.hpp"

#include "ns/core/log.hpp"

#include <raymath.h>
#include <rlgl.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>

namespace ns::graphics
{

namespace
{

constexpr const char* kLogTag = "NS_CITY_GFX";

bool equals_icase(const char* a, const char* b)
{
    if (a == nullptr || b == nullptr) return false;
    while (*a != '\0' && *b != '\0')
    {
        if (std::tolower(static_cast<unsigned char>(*a)) !=
            std::tolower(static_cast<unsigned char>(*b)))
        {
            return false;
        }
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

Color to_rl(const ns::country::RgbaColor& c)
{
    return Color{c.r, c.g, c.b, c.a};
}

struct MergedBoxBuilder
{
    struct BoxEntry
    {
        float cx, cy, cz;
        float w, h, d;
        ns::country::RgbaColor color;
    };

    static constexpr int kMaxBoxes = 96;
    BoxEntry boxes[kMaxBoxes]{};
    int count = 0;

    void add_box(float cx,
                 float cy,
                 float cz,
                 float w,
                 float h,
                 float d,
                 ns::country::RgbaColor color)
    {
        if (count < kMaxBoxes)
        {
            boxes[count++] = BoxEntry{cx, cy, cz, w, h, d, color};
        }
    }

    Model build_model(Texture2D fallback_white_tex, int& out_tris) const
    {
        out_tris = 0;
        if (count <= 0)
        {
            return Model{};
        }

        // 24 vertices and 36 indices (12 triangles) per box
        const int vcount = count * 24;
        const int tcount = count * 12;
        const int icount = tcount * 3;

        Mesh mesh{};
        mesh.vertexCount = vcount;
        mesh.triangleCount = tcount;
        mesh.vertices = static_cast<float*>(MemAlloc(static_cast<unsigned int>(vcount * 3 * sizeof(float))));
        mesh.normals = static_cast<float*>(MemAlloc(static_cast<unsigned int>(vcount * 3 * sizeof(float))));
        mesh.texcoords = static_cast<float*>(MemAlloc(static_cast<unsigned int>(vcount * 2 * sizeof(float))));
        mesh.colors = static_cast<unsigned char*>(MemAlloc(static_cast<unsigned int>(vcount * 4 * sizeof(unsigned char))));
        mesh.indices = static_cast<unsigned short*>(MemAlloc(static_cast<unsigned int>(icount * sizeof(unsigned short))));

        // Face definitions with subtle directional sun shade multiplier per face
        struct FaceSpec
        {
            float nx, ny, nz;
            int c[4][3];
            float shade;
        };
        static const FaceSpec kFaces[6] = {
            {0.0f, 0.0f, 1.0f, {{0, 0, 1}, {1, 0, 1}, {1, 1, 1}, {0, 1, 1}}, 0.88f},  // +Z
            {0.0f, 0.0f, -1.0f, {{1, 0, 0}, {0, 0, 0}, {0, 1, 0}, {1, 1, 0}}, 0.96f}, // -Z
            {1.0f, 0.0f, 0.0f, {{1, 0, 1}, {1, 0, 0}, {1, 1, 0}, {1, 1, 1}}, 0.94f},  // +X
            {-1.0f, 0.0f, 0.0f, {{0, 0, 0}, {0, 0, 1}, {0, 1, 1}, {0, 1, 0}}, 0.82f}, // -X
            {0.0f, 1.0f, 0.0f, {{0, 1, 1}, {1, 1, 1}, {1, 1, 0}, {0, 1, 0}}, 1.00f},  // +Y
            {0.0f, -1.0f, 0.0f, {{0, 0, 0}, {1, 0, 0}, {1, 0, 1}, {0, 0, 1}}, 0.72f}, // -Y
        };

        int v_cursor = 0;
        int i_cursor = 0;
        for (int b = 0; b < count; ++b)
        {
            const BoxEntry& e = boxes[b];
            const float xs[2]{e.cx - e.w * 0.5f, e.cx + e.w * 0.5f};
            const float ys[2]{e.cy - e.h * 0.5f, e.cy + e.h * 0.5f};
            const float zs[2]{e.cz - e.d * 0.5f, e.cz + e.d * 0.5f};

            for (int f = 0; f < 6; ++f)
            {
                const FaceSpec& fs = kFaces[f];
                const unsigned short base_v = static_cast<unsigned short>(v_cursor);
                const unsigned char cr = static_cast<unsigned char>(
                    std::min(255, static_cast<int>(static_cast<float>(e.color.r) * fs.shade)));
                const unsigned char cg = static_cast<unsigned char>(
                    std::min(255, static_cast<int>(static_cast<float>(e.color.g) * fs.shade)));
                const unsigned char cb = static_cast<unsigned char>(
                    std::min(255, static_cast<int>(static_cast<float>(e.color.b) * fs.shade)));

                for (int k = 0; k < 4; ++k)
                {
                    mesh.vertices[v_cursor * 3 + 0] = xs[fs.c[k][0]];
                    mesh.vertices[v_cursor * 3 + 1] = ys[fs.c[k][1]];
                    mesh.vertices[v_cursor * 3 + 2] = zs[fs.c[k][2]];

                    mesh.normals[v_cursor * 3 + 0] = fs.nx;
                    mesh.normals[v_cursor * 3 + 1] = fs.ny;
                    mesh.normals[v_cursor * 3 + 2] = fs.nz;

                    mesh.texcoords[v_cursor * 2 + 0] = (k == 1 || k == 2) ? 1.0f : 0.0f;
                    mesh.texcoords[v_cursor * 2 + 1] = (k == 2 || k == 3) ? 1.0f : 0.0f;

                    mesh.colors[v_cursor * 4 + 0] = cr;
                    mesh.colors[v_cursor * 4 + 1] = cg;
                    mesh.colors[v_cursor * 4 + 2] = cb;
                    mesh.colors[v_cursor * 4 + 3] = 255U;
                    ++v_cursor;
                }

                mesh.indices[i_cursor++] = static_cast<unsigned short>(base_v + 0U);
                mesh.indices[i_cursor++] = static_cast<unsigned short>(base_v + 1U);
                mesh.indices[i_cursor++] = static_cast<unsigned short>(base_v + 2U);
                mesh.indices[i_cursor++] = static_cast<unsigned short>(base_v + 0U);
                mesh.indices[i_cursor++] = static_cast<unsigned short>(base_v + 2U);
                mesh.indices[i_cursor++] = static_cast<unsigned short>(base_v + 3U);
            }
        }

        UploadMesh(&mesh, false);
        Model mdl = LoadModelFromMesh(mesh);
        ensure_model_diffuse_textures(mdl, fallback_white_tex);
        out_tris = tcount;
        return mdl;
    }
};

void find_idle_walk_clips(const Model& mdl,
                          const ModelAnimation* anims,
                          int anim_count,
                          int& out_idle,
                          int& out_walk)
{
    out_idle = 0;
    out_walk = (anim_count > 1) ? 1 : 0;
    for (int i = 0; i < anim_count; ++i)
    {
        if (!IsModelAnimationValid(mdl, anims[i]) || anims[i].frameCount <= 0)
        {
            continue;
        }
        if (equals_icase(anims[i].name, "idle")) out_idle = i;
        if (equals_icase(anims[i].name, "walk")) out_walk = i;
    }
}

int count_model_triangles(const Model& mdl)
{
    int tris = 0;
    for (int i = 0; i < mdl.meshCount; ++i)
    {
        tris += mdl.meshes[i].triangleCount;
    }
    return tris;
}

void draw_president_flag_pin(const ns::character::PlayerController& player,
                             const ns::country::CountryData* country,
                             FrameRenderStats& stats)
{
    const ns::core::Vec3& p = player.position();
    rlPushMatrix();
    rlTranslatef(p.x, p.y, p.z);
    rlRotatef(-player.facing_yaw_deg(), 0.0f, 1.0f, 0.0f);

    // Chest front is -Z around y=1.34; pin positioned on upper-left lapel (+0.095 X in local -Z forward frame)
    const std::size_t stripes =
        (country != nullptr && country->profile.flag_color_count > 0U)
            ? std::min<std::size_t>(country->profile.flag_color_count, 3U)
            : 2U;
    const float pin_h = 0.054f;
    const float stripe_h = pin_h / static_cast<float>(stripes);
    const float top_y = 1.385f;
    for (std::size_t s = 0; s < stripes; ++s)
    {
        const Color col = (country != nullptr && s < country->profile.flag_color_count)
                              ? to_rl(country->profile.flag_colors[s])
                              : ((s == 0) ? RED : WHITE);
        const float cy = top_y - (static_cast<float>(s) + 0.5f) * stripe_h;
        DrawCube(Vector3{-0.095f, cy, -0.125f}, 0.075f, stripe_h, 0.022f, col);
        stats.draw_calls += 1;
        stats.triangles += 12;
    }
    rlPopMatrix();
}

} // namespace

void ensure_model_diffuse_textures(Model& model, Texture2D fallback_white_tex)
{
    if (fallback_white_tex.id == 0U || model.materials == nullptr)
    {
        return;
    }
    for (int m = 0; m < model.materialCount; ++m)
    {
        if (model.materials[m].maps[MATERIAL_MAP_DIFFUSE].texture.id == 0U)
        {
            model.materials[m].maps[MATERIAL_MAP_DIFFUSE].texture = fallback_white_tex;
        }
    }
}

void init_city_render_resources(CityRenderResources& res)
{
    if (res.white_tex.id == 0U)
    {
        Image img = GenImageColor(2, 2, WHITE);
        res.white_tex = LoadTextureFromImage(img);
        UnloadImage(img);
    }

    if (!res.chars_loaded)
    {
        const char* pres_path = "models/president.glb";
#if !defined(__ANDROID__)
        if (!FileExists(pres_path) && FileExists("assets/models/president.glb"))
        {
            pres_path = "assets/models/president.glb";
        }
#endif
        res.president_model = LoadModel(pres_path);
        if (IsModelValid(res.president_model))
        {
            ensure_model_diffuse_textures(res.president_model, res.white_tex);
            res.president_anims = LoadModelAnimations(pres_path, &res.president_anim_count);
            if (res.president_anims != nullptr && res.president_anim_count > 0)
            {
                find_idle_walk_clips(res.president_model,
                                     res.president_anims,
                                     res.president_anim_count,
                                     res.pres_idle_idx,
                                     res.pres_walk_idx);
            }
            NS_LOG_I(kLogTag,
                     "Loaded president.glb meshes=%d bones=%d anims=%d",
                     res.president_model.meshCount,
                     res.president_model.boneCount,
                     res.president_anim_count);
        }
        else
        {
            NS_LOG_E(kLogTag, "Failed to load %s", pres_path);
        }

        const char* npc_path = "models/npc.glb";
#if !defined(__ANDROID__)
        if (!FileExists(npc_path) && FileExists("assets/models/npc.glb"))
        {
            npc_path = "assets/models/npc.glb";
        }
#endif
        res.npc_model = LoadModel(npc_path);
        if (IsModelValid(res.npc_model))
        {
            ensure_model_diffuse_textures(res.npc_model, res.white_tex);
            res.npc_anims = LoadModelAnimations(npc_path, &res.npc_anim_count);
            if (res.npc_anims != nullptr && res.npc_anim_count > 0)
            {
                find_idle_walk_clips(res.npc_model,
                                     res.npc_anims,
                                     res.npc_anim_count,
                                     res.npc_idle_idx,
                                     res.npc_walk_idx);
            }
            NS_LOG_I(kLogTag,
                     "Loaded npc.glb meshes=%d bones=%d anims=%d",
                     res.npc_model.meshCount,
                     res.npc_model.boneCount,
                     res.npc_anim_count);
        }
        else
        {
            NS_LOG_E(kLogTag, "Failed to load %s", npc_path);
        }
        res.chars_loaded = true;
    }
}

bool rebuild_city_static_meshes(CityRenderResources& res, const ns::world::CityMapData& city)
{
    if (res.meshes_ready)
    {
        if (IsModelValid(res.terrain_model)) UnloadModel(res.terrain_model);
        if (IsModelValid(res.blocks_model)) UnloadModel(res.blocks_model);
        res.terrain_model = Model{};
        res.blocks_model = Model{};
        res.meshes_ready = false;
    }

    init_city_render_resources(res);

    // 1. Merged terrain + roads + sidewalks (1 single draw call!)
    MergedBoxBuilder terrain_builder;
    const float ext = city.half_extent_m * 2.0f;
    terrain_builder.add_box(0.0f, -0.10f, 0.0f, ext, 0.20f, ext, city.ground_color);
    for (std::size_t i = 0; i < city.road_count; ++i)
    {
        const ns::world::FlatRectDef& r = city.roads[i];
        terrain_builder.add_box(r.x, 0.01f, r.z, r.w, 0.03f, r.d, r.color);
    }
    for (std::size_t i = 0; i < city.sidewalk_count; ++i)
    {
        const ns::world::FlatRectDef& s = city.sidewalks[i];
        terrain_builder.add_box(s.x, 0.05f, s.z, s.w, 0.12f, s.d, s.color);
    }
    res.terrain_model = terrain_builder.build_model(res.white_tex, res.terrain_tris);

    // 2. Merged residential/commercial city blocks + roof trim (1 single draw call!)
    MergedBoxBuilder blocks_builder;
    for (std::size_t i = 0; i < city.building_count; ++i)
    {
        const ns::world::BuildingDef& b = city.buildings[i];
        blocks_builder.add_box(b.x, b.h * 0.5f, b.z, b.w, b.h, b.d, b.color);
        const ns::country::RgbaColor roof_col{
            static_cast<std::uint8_t>(std::max(0, static_cast<int>(b.color.r) - 26)),
            static_cast<std::uint8_t>(std::max(0, static_cast<int>(b.color.g) - 26)),
            static_cast<std::uint8_t>(std::max(0, static_cast<int>(b.color.b) - 26)),
            255U};
        blocks_builder.add_box(
            b.x, b.h + 0.25f, b.z, b.w * 0.86f, 0.5f, b.d * 0.86f, roof_col);
    }
    res.blocks_model = blocks_builder.build_model(res.white_tex, res.blocks_tris);
    res.meshes_ready = true;
    NS_LOG_I(kLogTag,
             "Built merged city meshes: terrain_tris=%d blocks_tris=%d (2 static draw calls)",
             res.terrain_tris,
             res.blocks_tris);
    return true;
}

void unload_city_render_resources(CityRenderResources& res)
{
    if (res.meshes_ready)
    {
        if (IsModelValid(res.terrain_model)) UnloadModel(res.terrain_model);
        if (IsModelValid(res.blocks_model)) UnloadModel(res.blocks_model);
        res.terrain_model = Model{};
        res.blocks_model = Model{};
        res.meshes_ready = false;
    }
    if (res.president_anims != nullptr && res.president_anim_count > 0)
    {
        UnloadModelAnimations(res.president_anims, res.president_anim_count);
    }
    res.president_anims = nullptr;
    res.president_anim_count = 0;
    if (IsModelValid(res.president_model)) UnloadModel(res.president_model);
    res.president_model = Model{};

    if (res.npc_anims != nullptr && res.npc_anim_count > 0)
    {
        UnloadModelAnimations(res.npc_anims, res.npc_anim_count);
    }
    res.npc_anims = nullptr;
    res.npc_anim_count = 0;
    if (IsModelValid(res.npc_model)) UnloadModel(res.npc_model);
    res.npc_model = Model{};
    res.chars_loaded = false;

    if (res.white_tex.id != 0U)
    {
        UnloadTexture(res.white_tex);
        res.white_tex = Texture2D{};
    }
}

void render_city_world_3d(CityRenderResources& res,
                          const ns::world::CityWorld& world,
                          const ns::character::PlayerController& player,
                          const ns::country::CountryData* country,
                          int nearby_landmark_idx,
                          bool interact_down,
                          float sim_dt,
                          bool paused,
                          FrameRenderStats& out_stats)
{
    out_stats = FrameRenderStats{};
    const ns::world::CityMapData& city = world.map();

    if (res.meshes_ready)
    {
        if (IsModelValid(res.terrain_model))
        {
            DrawModel(res.terrain_model, Vector3{0.0f, 0.0f, 0.0f}, 1.0f, WHITE);
            out_stats.draw_calls += 1;
            out_stats.triangles += res.terrain_tris;
        }
        if (IsModelValid(res.blocks_model))
        {
            DrawModel(res.blocks_model, Vector3{0.0f, 0.0f, 0.0f}, 1.0f, WHITE);
            out_stats.draw_calls += 1;
            out_stats.triangles += res.blocks_tris;
        }
    }

    // 5 Color-coded Landmarks
    for (std::size_t i = 0; i < city.landmark_count; ++i)
    {
        const ns::world::LandmarkDef& lm = city.landmarks[i];
        const bool is_near = (static_cast<int>(i) == nearby_landmark_idx);
        const Color col = to_rl(lm.color);

        DrawCube(Vector3{lm.x, lm.h * 0.5f, lm.z}, lm.w, lm.h, lm.d, col);
        out_stats.draw_calls += 1;
        out_stats.triangles += 12;

        // Distinct architectural cap + glowing interaction ring at interact_pos
        const Color roof_col{
            static_cast<unsigned char>(std::min(255, col.r + 22)),
            static_cast<unsigned char>(std::min(255, col.g + 22)),
            static_cast<unsigned char>(std::min(255, col.b + 22)),
            255};
        DrawCube(Vector3{lm.x, lm.h + 0.55f, lm.z}, lm.w * 0.72f, 1.1f, lm.d * 0.72f, roof_col);
        out_stats.draw_calls += 1;
        out_stats.triangles += 12;

        // Interaction marker pad on sidewalk
        const Color pad_col = is_near ? GOLD : Color{col.r, col.g, col.b, 200};
        DrawCylinder(Vector3{lm.interact_x, 0.14f, lm.interact_z},
                     is_near ? 1.55f : 1.15f,
                     is_near ? 1.55f : 1.15f,
                     0.06f,
                     12,
                     pad_col);
        out_stats.draw_calls += 1;
        out_stats.triangles += 24;
    }

    if (!paused)
    {
        res.anim_time_sec += static_cast<double>(sim_dt);
    }

    // Player President GLB + Flag Pin
    const ns::core::Vec3& ppos = player.position();
    DrawCylinder(Vector3{ppos.x, 0.03f, ppos.z}, 0.42f, 0.42f, 0.02f, 12, Color{10, 14, 22, 130});
    out_stats.draw_calls += 1;
    out_stats.triangles += 24;

    if (IsModelValid(res.president_model))
    {
        const bool is_moving = (player.locomotion_state() != ns::character::LocomotionState::Idle);
        if (res.president_anims != nullptr && res.president_anim_count > 0)
        {
            const int clip_idx = is_moving ? res.pres_walk_idx : res.pres_idle_idx;
            const ModelAnimation& anim = res.president_anims[clip_idx];
            if (anim.frameCount > 0)
            {
                const float rate =
                    (player.locomotion_state() == ns::character::LocomotionState::Run) ? 1.65f : 1.0f;
                const double wrapped = std::fmod(res.anim_time_sec * static_cast<double>(rate), 1.0);
                const int frame =
                    static_cast<int>(wrapped * static_cast<double>(anim.frameCount)) % anim.frameCount;
                UpdateModelAnimation(res.president_model, anim, frame);
            }
        }

        rlPushMatrix();
        rlTranslatef(ppos.x, ppos.y, ppos.z);
        rlRotatef(-player.facing_yaw_deg(), 0.0f, 1.0f, 0.0f);
        DrawModel(res.president_model,
                  Vector3{0.0f, 0.0f, 0.0f},
                  1.0f,
                  interact_down ? Color{255, 240, 200, 255} : WHITE);
        rlPopMatrix();

        out_stats.draw_calls += res.president_model.meshCount;
        out_stats.triangles += count_model_triangles(res.president_model);
    }
    draw_president_flag_pin(player, country, out_stats);

    // Up to 10 bright NPCs sharing npc.glb
    const ns::world::NpcRuntimeState* npcs = world.npc_states();
    const int npc_tris = IsModelValid(res.npc_model) ? count_model_triangles(res.npc_model) : 0;
    for (std::size_t i = 0; i < city.npc_count && i < ns::world::kMaxNpcs; ++i)
    {
        const ns::world::NpcDef& ndef = city.npcs[i];
        const ns::world::NpcRuntimeState& nst = npcs[i];

        DrawCylinder(Vector3{nst.pos.x, 0.03f, nst.pos.z},
                     0.38f,
                     0.38f,
                     0.02f,
                     10,
                     Color{10, 14, 22, 110});
        out_stats.draw_calls += 1;
        out_stats.triangles += 20;

        if (IsModelValid(res.npc_model))
        {
            if (res.npc_anims != nullptr && res.npc_anim_count > 0)
            {
                const int clip_idx = nst.walking ? res.npc_walk_idx : res.npc_idle_idx;
                const ModelAnimation& anim = res.npc_anims[clip_idx];
                if (anim.frameCount > 0)
                {
                    const double phase = std::fmod(res.anim_time_sec + static_cast<double>(i) * 0.13, 1.0);
                    const int frame =
                        static_cast<int>(phase * static_cast<double>(anim.frameCount)) % anim.frameCount;
                    UpdateModelAnimation(res.npc_model, anim, frame);
                }
            }

            rlPushMatrix();
            rlTranslatef(nst.pos.x, nst.pos.y, nst.pos.z);
            rlRotatef(-nst.yaw_deg, 0.0f, 1.0f, 0.0f);
            DrawModel(res.npc_model, Vector3{0.0f, 0.0f, 0.0f}, 1.0f, to_rl(ndef.color));
            rlPopMatrix();

            out_stats.draw_calls += res.npc_model.meshCount;
            out_stats.triangles += npc_tris;
        }
    }
}

void draw_landmark_screen_labels(const ns::world::CityMapData& city,
                                 const Camera3D& camera,
                                 int nearby_landmark_idx,
                                 int screen_w,
                                 int screen_h)
{
    const Vector3 cam_fwd = Vector3Normalize(Vector3Subtract(camera.target, camera.position));

    for (std::size_t i = 0; i < city.landmark_count; ++i)
    {
        const ns::world::LandmarkDef& lm = city.landmarks[i];
        const Vector3 world_pt{lm.x, lm.h + 2.1f, lm.z};
        const Vector3 to_pt = Vector3Subtract(world_pt, camera.position);
        if (Vector3DotProduct(to_pt, cam_fwd) <= 0.5f)
        {
            continue;
        }
        const float dist_sq = to_pt.x * to_pt.x + to_pt.y * to_pt.y + to_pt.z * to_pt.z;
        if (dist_sq > 95.0f * 95.0f)
        {
            continue;
        }

        const Vector2 sp = GetWorldToScreen(world_pt, camera);
        if (sp.x < -80.0f || sp.x > static_cast<float>(screen_w) + 80.0f ||
            sp.y < 105.0f || sp.y > static_cast<float>(screen_h) - 60.0f)
        {
            continue;
        }

        const bool is_near = (static_cast<int>(i) == nearby_landmark_idx);
        const char* text = TextFormat("[%s] %s", lm.short_tag, lm.label);
        const int font_sz = is_near ? 18 : 15;
        const int tw = MeasureText(text, font_sz);
        const int bx = static_cast<int>(sp.x) - (tw / 2) - 10;
        const int by = static_cast<int>(sp.y) - 14;
        const int bw = tw + 20;
        const int bh = font_sz + 10;

        const Color accent = to_rl(lm.color);
        DrawRectangle(bx, by, bw, bh, is_near ? Color{22, 40, 26, 230} : Color{14, 22, 34, 200});
        DrawRectangle(bx, by, 6, bh, accent);
        DrawRectangleLines(bx, by, bw, bh, is_near ? GOLD : accent);
        DrawText(text, bx + 11, by + 5, font_sz, is_near ? GOLD : RAYWHITE);
    }
}

} // namespace ns::graphics
