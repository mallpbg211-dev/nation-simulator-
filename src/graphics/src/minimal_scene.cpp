#include "ns/graphics/minimal_scene.hpp"

#include "city_mesh_builder.hpp"
#include "game_modals.hpp"

#include "ns/camera/orbit_camera.hpp"
#include "ns/character/player_controller.hpp"
#include "ns/core/log.hpp"
#include "ns/core/model_bench_state.hpp"
#include "ns/country/country_loader.hpp"
#include "ns/country/country_select_state.hpp"
#include "ns/input/raylib_input_adapter.hpp"
#include "ns/platform/save_storage.hpp"
#include "ns/platform/storage_test.hpp"
#include "ns/save/save_serializer.hpp"
#include "ns/sim/game_simulation.hpp"
#include "ns/sim/sim_config_loader.hpp"
#include "ns/world/city_loader.hpp"
#include "ns/world/city_world.hpp"

#include <raylib.h>
#include <rlgl.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>

namespace ns::graphics
{

namespace
{

constexpr const char* kLogTag = "NS_MAIN";
constexpr int kTargetWidth = 1600;
constexpr int kTargetHeight = 720;
constexpr int kTargetFps = 60;
constexpr int kBudgetMaxDrawCalls = 150;
constexpr int kBudgetMaxTriangles = 100000;

bool raylib_read_data_asset(const char* relative_path,
                            char* out_buf,
                            std::size_t out_cap,
                            std::size_t& out_len,
                            void* /*user_ctx*/)
{
    out_len = 0;
    if (relative_path == nullptr || out_buf == nullptr || out_cap < 2)
    {
        return false;
    }

    char apk_path[256]{};
    std::snprintf(apk_path, sizeof(apk_path), "data/%s", relative_path);
    int bytes_read = 0;
    unsigned char* raw = LoadFileData(apk_path, &bytes_read);
    if (raw == nullptr || bytes_read <= 0)
    {
        if (raw != nullptr) UnloadFileData(raw);
        return ns::country::posix_read_asset("assets/data", relative_path, out_buf, out_cap, out_len);
    }

    const std::size_t copy_len =
        std::min(static_cast<std::size_t>(bytes_read), out_cap - 1);
    std::memcpy(out_buf, raw, copy_len);
    out_buf[copy_len] = '\0';
    out_len = copy_len;
    UnloadFileData(raw);
    return static_cast<std::size_t>(bytes_read) < out_cap;
}

Color to_rl(const ns::country::RgbaColor& c)
{
    return Color{c.r, c.g, c.b, c.a};
}

class TapEdgeDetector
{
public:
    bool next_new_tap(const ns::input::InputFrame& input, float& out_x, float& out_y)
    {
        bool found = false;
        for (std::size_t i = 0; i < input.active_touch_count; ++i)
        {
            const std::int32_t id = input.active_touches[i].id;
            if (!had_id(id))
            {
                out_x = input.active_touches[i].x;
                out_y = input.active_touches[i].y;
                found = true;
                break;
            }
        }
        prev_count_ = input.active_touch_count;
        for (std::size_t i = 0; i < prev_count_ && i < ns::input::kMaxTouchSamples; ++i)
        {
            prev_ids_[i] = input.active_touches[i].id;
        }
        return found;
    }

    void reset() { prev_count_ = 0; }

private:
    bool had_id(std::int32_t id) const
    {
        for (std::size_t i = 0; i < prev_count_ && i < ns::input::kMaxTouchSamples; ++i)
        {
            if (prev_ids_[i] == id) return true;
        }
        return false;
    }

    std::size_t prev_count_ = 0;
    std::int32_t prev_ids_[ns::input::kMaxTouchSamples]{-1, -1, -1, -1, -1, -1, -1, -1};
};

struct ModelBenchRuntime
{
    bool model_loaded = false;
    Model model{};
    ModelAnimation* anims = nullptr;
    int anim_count = 0;
    int anim_indices[2]{-1, -1};
    double anim_time_sec = 0.0;
    ns::core::ModelBenchmarkState state{};
};

bool equals_ignore_case(const char* a, const char* b)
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

void unload_bench_model(ModelBenchRuntime& rt)
{
    if (rt.anims != nullptr && rt.anim_count > 0)
    {
        UnloadModelAnimations(rt.anims, rt.anim_count);
    }
    rt.anims = nullptr;
    rt.anim_count = 0;
    if (rt.model_loaded) UnloadModel(rt.model);
    rt.model = Model{};
    rt.model_loaded = false;
    rt.anim_indices[0] = -1;
    rt.anim_indices[1] = -1;
    rt.anim_time_sec = 0.0;
}

void load_bench_model(ModelBenchRuntime& rt,
                      ns::core::BenchModelFormat fmt,
                      Texture2D fallback_white_tex)
{
    unload_bench_model(rt);

    const char* fmt_label = ns::core::model_format_label(fmt);
    const char* asset_path = ns::core::model_asset_path(fmt);
    if (asset_path[0] == '\0')
    {
        ns::core::reset_bench_load_metrics(rt.state);
        return;
    }

    const double t0 = GetTime();
    rt.model = LoadModel(asset_path);
    const int loaded_meshes = rt.model.meshCount;
    const int loaded_bones = rt.model.boneCount;
    if (!IsModelValid(rt.model) || loaded_meshes <= 0)
    {
        const double elapsed_ms = (GetTime() - t0) * 1000.0;
        if (rt.model.meshes != nullptr || rt.model.materials != nullptr) UnloadModel(rt.model);
        rt.model = Model{};
        ns::core::set_bench_load_result(rt.state, fmt, false, elapsed_ms, loaded_meshes, 0, 0,
                                        loaded_bones, 0, "LoadModel failed / invalid mesh");
        return;
    }

    // Restore 1x1 white diffuse texture when LoadIQM cleared default white texture (id == 0).
    ensure_model_diffuse_textures(rt.model, fallback_white_tex);

    int total_vertices = 0;
    int total_triangles = 0;
    for (int m = 0; m < loaded_meshes; ++m)
    {
        total_vertices += rt.model.meshes[m].vertexCount;
        total_triangles += rt.model.meshes[m].triangleCount;
    }

    rt.anims = LoadModelAnimations(asset_path, &rt.anim_count);
    const double elapsed_ms = (GetTime() - t0) * 1000.0;

    if (rt.anims == nullptr || rt.anim_count <= 0)
    {
        UnloadModel(rt.model);
        rt.model = Model{};
        rt.anims = nullptr;
        rt.anim_count = 0;
        ns::core::set_bench_load_result(rt.state, fmt, false, elapsed_ms, loaded_meshes,
                                        total_vertices, total_triangles, loaded_bones, 0,
                                        "LoadModelAnimations returned 0 clips");
        return;
    }

    int valid_anim_count = 0;
    int idle_idx = -1;
    int walk_idx = -1;
    for (int i = 0; i < rt.anim_count; ++i)
    {
        if (IsModelAnimationValid(rt.model, rt.anims[i]) && rt.anims[i].frameCount > 0)
        {
            ++valid_anim_count;
            if (idle_idx < 0 && equals_ignore_case(rt.anims[i].name, "idle")) idle_idx = i;
            if (walk_idx < 0 && equals_ignore_case(rt.anims[i].name, "walk")) walk_idx = i;
        }
    }

    if (valid_anim_count <= 0)
    {
        const int loaded_anims = rt.anim_count;
        UnloadModelAnimations(rt.anims, rt.anim_count);
        UnloadModel(rt.model);
        rt.anims = nullptr;
        rt.anim_count = 0;
        rt.model = Model{};
        ns::core::set_bench_load_result(rt.state, fmt, false, elapsed_ms, loaded_meshes,
                                        total_vertices, total_triangles, loaded_bones, loaded_anims,
                                        "IsModelAnimationValid failed");
        return;
    }

    rt.anim_indices[0] = (idle_idx >= 0) ? idle_idx : 0;
    rt.anim_indices[1] = (walk_idx >= 0) ? walk_idx : ((rt.anim_count > 1) ? 1 : 0);
    rt.model_loaded = true;
    rt.anim_time_sec = 0.0;

    ns::core::set_bench_load_result(rt.state, fmt, true, elapsed_ms, rt.model.meshCount,
                                    total_vertices, total_triangles, rt.model.boneCount,
                                    rt.anim_count, "");
    const int active_clip = rt.anim_indices[(rt.state.clip == ns::core::BenchAnimClip::Walk) ? 1 : 0];
    rt.state.current_anim_frames = rt.anims[active_clip].frameCount;
    NS_LOG_I(kLogTag, "ModelBench PASS: fmt=%s time=%.2fms tris=%d", fmt_label, elapsed_ms, total_triangles);
}

const char* storage_status_label(ns::core::StorageTestStatus s)
{
    if (s == ns::core::StorageTestStatus::Passed) return "PASS";
    if (s == ns::core::StorageTestStatus::Failed) return "FAIL";
    return "NOT RUN";
}

Color storage_status_color(ns::core::StorageTestStatus s)
{
    if (s == ns::core::StorageTestStatus::Passed) return GREEN;
    if (s == ns::core::StorageTestStatus::Failed) return RED;
    return LIGHTGRAY;
}

const char* locomotion_label(ns::character::LocomotionState s)
{
    if (s == ns::character::LocomotionState::Run) return "RUN";
    if (s == ns::character::LocomotionState::Walk) return "WALK";
    return "IDLE";
}

void trigger_storage_test(ns::core::Phase1AppState& state)
{
    const ns::platform::StorageTestResult res = ns::platform::run_phase1_storage_roundtrip();
    state.storage_status = res.status;
    state.storage_counter = res.roundtrip_counter;
}

void draw_touch_button(const ns::input::Rect& rect,
                       const char* label,
                       const char* sub_label,
                       bool highlighted,
                       Color base_color,
                       Color active_color)
{
    const int rx = static_cast<int>(rect.x);
    const int ry = static_cast<int>(rect.y);
    const int rw = static_cast<int>(rect.w);
    const int rh = static_cast<int>(rect.h);
    DrawRectangle(rx, ry, rw, rh, highlighted ? active_color : base_color);
    DrawRectangleLines(rx, ry, rw, rh, highlighted ? WHITE : Color{180, 205, 235, 255});
    DrawText(label, rx + 12, ry + 16, 20, RAYWHITE);
    DrawText(sub_label, rx + 12, ry + 46, 15, highlighted ? YELLOW : LIGHTGRAY);
}

void draw_debug_arena_props(FrameRenderStats& stats)
{
    DrawPlane(Vector3{0.0f, 0.0f, 0.0f}, Vector2{48.0f, 48.0f}, Color{46, 62, 78, 255});
    DrawGrid(48, 1.0f);
    stats.draw_calls += 2;
    stats.triangles += 2;

    const Vector3 pillars[] = {
        Vector3{-8.0f, 1.25f, -8.0f},
        Vector3{8.0f, 1.25f, -8.0f},
        Vector3{-8.0f, 1.25f, 8.0f},
        Vector3{8.0f, 1.25f, 8.0f},
    };
    const Color pillar_colors[] = {
        Color{92, 132, 168, 255},
        Color{104, 152, 128, 255},
        Color{164, 132, 86, 255},
        Color{148, 102, 132, 255},
    };
    for (int i = 0; i < 4; ++i)
    {
        DrawCube(pillars[i], 1.2f, 2.5f, 1.2f, pillar_colors[i]);
        stats.draw_calls += 1;
        stats.triangles += 12;
    }
}

void draw_debug_capsule(const ns::character::PlayerController& player,
                        bool interact_active,
                        FrameRenderStats& stats)
{
    const ns::core::Vec3& pos = player.position();
    const ns::character::CharacterConfig& cfg = player.config();
    const float r = cfg.capsule_radius;
    const float h = cfg.capsule_height;

    DrawCylinder(Vector3{pos.x, cfg.floor_y + 0.005f, pos.z},
                 r * 1.2f, r * 1.2f, 0.01f, 16, Color{12, 16, 24, 135});
    stats.draw_calls += 1;
    stats.triangles += 32;

    Color body_color = Color{76, 154, 214, 255};
    if (player.locomotion_state() == ns::character::LocomotionState::Run) body_color = Color{78, 196, 134, 255};
    if (interact_active) body_color = Color{240, 188, 72, 255};

    rlPushMatrix();
    rlTranslatef(pos.x, pos.y, pos.z);
    rlRotatef(-player.facing_yaw_deg(), 0.0f, 1.0f, 0.0f);
    DrawCapsule(Vector3{0.0f, r, 0.0f}, Vector3{0.0f, h - r, 0.0f}, r, 12, 6, body_color);
    DrawCube(Vector3{0.0f, h - 0.34f, -r + 0.03f}, 0.36f, 0.14f, 0.16f, interact_active ? RED : GOLD);
    rlPopMatrix();
    stats.draw_calls += 2;
    stats.triangles += 160;
}

void draw_bench_models(ModelBenchRuntime& rt,
                       float sim_dt,
                       bool paused,
                       FrameRenderStats& stats)
{
    if (!rt.state.active || !rt.model_loaded || rt.anim_count <= 0) return;

    const int clip_slot = (rt.state.clip == ns::core::BenchAnimClip::Walk) ? 1 : 0;
    const int anim_idx = rt.anim_indices[clip_slot];
    if (anim_idx < 0 || anim_idx >= rt.anim_count) return;

    const ModelAnimation& anim = rt.anims[anim_idx];
    rt.state.current_anim_frames = anim.frameCount;
    if (anim.frameCount <= 0) return;

    if (!paused) rt.anim_time_sec += static_cast<double>(sim_dt);
    const double wrapped_sec = std::fmod(rt.anim_time_sec, 1.0);
    const int frame_idx =
        static_cast<int>(wrapped_sec * static_cast<double>(anim.frameCount)) % anim.frameCount;

    const Color tint = (rt.state.format == ns::core::BenchModelFormat::Glb)
                           ? Color{210, 228, 248, 255}
                           : Color{246, 228, 198, 255};
    int tris_per_model = 0;
    for (int m = 0; m < rt.model.meshCount; ++m) tris_per_model += rt.model.meshes[m].triangleCount;

    for (int i = 0; i < rt.state.instance_count; ++i)
    {
        UpdateModelAnimation(rt.model, anim, frame_idx);
        const ns::core::Vec3 p = ns::core::compute_bench_instance_position(i, rt.state.instance_count);
        DrawModel(rt.model, Vector3{p.x, p.y, p.z}, 1.0f, tint);
        stats.draw_calls += rt.model.meshCount;
        stats.triangles += tris_per_model;
    }
}

void draw_input_overlay(const ns::input::InputFrame& input,
                        const ns::input::TouchLayout& layout,
                        bool debug_mode,
                        bool allow_model_bench,
                        const ns::core::ModelBenchmarkState& bench,
                        const char* interact_hint)
{
    if (input.joystick.active)
    {
        const int ox = static_cast<int>(input.joystick.origin_x);
        const int oy = static_cast<int>(input.joystick.origin_y);
        const int kx = static_cast<int>(input.joystick.knob_x);
        const int ky = static_cast<int>(input.joystick.knob_y);
        DrawCircle(ox, oy, input.joystick.radius, Color{40, 95, 160, 75});
        DrawCircleLines(ox, oy, input.joystick.radius, Color{140, 210, 255, 220});
        DrawLine(ox, oy, kx, ky, Color{140, 230, 255, 220});
        DrawCircle(kx, ky, 32.0f, Color{100, 210, 255, 210});
    }

    const bool interact_down = input.is_down(ns::input::InputButton::Interact);
    const bool has_target = (interact_hint != nullptr && interact_hint[0] != '\0');
    draw_touch_button(layout.interact_button,
                      "INTERACT",
                      has_target ? interact_hint : (interact_down ? "ACTIVE" : "DEKATI GEDUNG"),
                      interact_down || has_target,
                      Color{35, 70, 110, 185},
                      has_target ? Color{178, 128, 36, 235} : Color{65, 155, 230, 230});

    draw_touch_button(layout.run_button,
                      "RUN",
                      input.run_toggled ? "ON (4.0m/s)" : "OFF (1.6m/s)",
                      input.run_toggled,
                      Color{45, 75, 65, 185},
                      Color{55, 175, 110, 230});

    draw_touch_button(layout.debug_button,
                      "DEBUG",
                      debug_mode ? "HIDE" : "SHOW",
                      debug_mode || input.is_down(ns::input::InputButton::DebugToggle),
                      Color{52, 60, 74, 185},
                      Color{110, 130, 165, 225});

    if (debug_mode)
    {
        draw_touch_button(layout.retest_button,
                          "R/W TEST",
                          "RE-RUN FILE",
                          input.is_down(ns::input::InputButton::StorageRetest),
                          Color{70, 55, 40, 195},
                          Color{195, 130, 55, 235});

        draw_touch_button(layout.model_test_button,
                          "MODEL TEST",
                          bench.active ? "CLOSE" : "GLB / IQM",
                          bench.active || input.is_down(ns::input::InputButton::ModelTestToggle),
                          Color{55, 52, 84, 195},
                          Color{120, 105, 195, 235});

        if (allow_model_bench && bench.active)
        {
            const bool is_glb = (bench.format == ns::core::BenchModelFormat::Glb);
            const bool is_iqm = (bench.format == ns::core::BenchModelFormat::Iqm);
            draw_touch_button(layout.model_anim_button, "ANIM CLIP",
                              (bench.clip == ns::core::BenchAnimClip::Walk) ? "WALK" : "IDLE",
                              bench.clip == ns::core::BenchAnimClip::Walk,
                              Color{48, 72, 92, 200}, Color{72, 148, 196, 235});
            draw_touch_button(layout.model_glb_button, "LOAD GLB",
                              is_glb ? "ACTIVE" : "TEST .glb",
                              is_glb || input.is_down(ns::input::InputButton::ModelLoadGlb),
                              Color{44, 68, 94, 200}, Color{70, 145, 215, 235});
            draw_touch_button(layout.model_iqm_button, "LOAD IQM",
                              is_iqm ? "ACTIVE" : "TEST .iqm",
                              is_iqm || input.is_down(ns::input::InputButton::ModelLoadIqm),
                              Color{84, 64, 44, 200}, Color{196, 135, 65, 235});
            draw_touch_button(layout.model_dec_button, "- COUNT",
                              TextFormat("N=%d", bench.instance_count),
                              input.is_down(ns::input::InputButton::ModelCountDec),
                              Color{74, 48, 52, 200}, Color{175, 85, 92, 235});
            draw_touch_button(layout.model_inc_button, "+ COUNT",
                              TextFormat("N=%d", bench.instance_count),
                              input.is_down(ns::input::InputButton::ModelCountInc),
                              Color{45, 78, 58, 200}, Color{68, 175, 112, 235});
        }
    }
}

void draw_country_select_screen(const ns::country::CountrySessionState& session,
                                const ns::country::CountrySelectLayout& ui_layout,
                                const ns::input::TouchLayout& touch_layout,
                                const ns::save::SaveHeaderSummary& save_summary,
                                const char* menu_status_msg,
                                int screen_w,
                                int screen_h)
{
    const int x0 = static_cast<int>(touch_layout.safe_area.left);
    const int y0 = static_cast<int>(touch_layout.safe_area.top);

    DrawText("NATION SIMULATOR  |  PILIH NEGARA", x0, y0 + 6, 30, RAYWHITE);
    DrawText(TextFormat("Republik Presidensial  |  %dx%d %s",
                        screen_w, screen_h, (screen_w > screen_h) ? "LANDSCAPE" : "PORTRAIT"),
             x0, y0 + 44, 18, SKYBLUE);

    const ns::country::UiRect& qdbg = ui_layout.quick_debug_button;
    DrawRectangle(static_cast<int>(qdbg.x), static_cast<int>(qdbg.y),
                  static_cast<int>(qdbg.w), static_cast<int>(qdbg.h), Color{52, 60, 74, 210});
    DrawRectangleLines(static_cast<int>(qdbg.x), static_cast<int>(qdbg.y),
                       static_cast<int>(qdbg.w), static_cast<int>(qdbg.h), Color{170, 195, 225, 255});
    DrawText("MODE DEBUG", static_cast<int>(qdbg.x) + 14, static_cast<int>(qdbg.y) + 18, 20, RAYWHITE);
    DrawText("TES PHASE 2", static_cast<int>(qdbg.x) + 14, static_cast<int>(qdbg.y) + 46, 15, LIGHTGRAY);

    if (!session.catalog_loaded || session.catalog.country_count == 0)
    {
        DrawRectangle(x0, y0 + 120, screen_w - x0 * 2, 140, Color{90, 24, 24, 220});
        DrawRectangleLines(x0, y0 + 120, screen_w - x0 * 2, 140, RED);
        DrawText("GAGAL MEMUAT DATA NEGARA (assets/data/countries/)", x0 + 20, y0 + 144, 22, RED);
        DrawText(session.load_error, x0 + 20, y0 + 184, 18, RAYWHITE);
        return;
    }

    for (std::size_t i = 0; i < ui_layout.card_count && i < session.catalog.country_count; ++i)
    {
        const ns::country::CountryData& c = session.catalog.countries[i];
        const ns::country::UiRect& r = ui_layout.country_cards[i];
        const int rx = static_cast<int>(r.x);
        const int ry = static_cast<int>(r.y);
        const int rw = static_cast<int>(r.w);
        const int rh = static_cast<int>(r.h);
        const bool selected = (i == session.selected_country_index);

        DrawRectangle(rx, ry, rw, rh, selected ? Color{30, 58, 92, 235} : Color{20, 32, 48, 215});
        DrawRectangleLinesEx(Rectangle{r.x, r.y, r.w, r.h}, selected ? 3.0f : 1.0f,
                             selected ? GOLD : Color{95, 130, 175, 220});

        const int flag_x = rx + 16;
        const int flag_y = ry + 16;
        const int flag_w = 78;
        const int flag_h = 48;
        const std::size_t stripes = std::max<std::size_t>(1, c.profile.flag_color_count);
        const int stripe_h = flag_h / static_cast<int>(stripes);
        for (std::size_t s = 0; s < stripes; ++s)
        {
            const int sy = flag_y + static_cast<int>(s) * stripe_h;
            const int sh = (s + 1 == stripes) ? (flag_y + flag_h - sy) : stripe_h;
            DrawRectangle(flag_x, sy, flag_w, sh, to_rl(c.profile.flag_colors[s]));
        }
        DrawRectangleLines(flag_x, flag_y, flag_w, flag_h, WHITE);

        DrawText(c.profile.name, flag_x + flag_w + 14, flag_y + 2, 22, RAYWHITE);
        DrawText(TextFormat("Ibu Kota: %s  [Tier %s]", c.profile.capital, c.tier_info.tier),
                 flag_x + flag_w + 14, flag_y + 30, 16, LIGHTGRAY);

        DrawText(c.profile.government_label, rx + 16, ry + 84, 18, SKYBLUE);
        DrawText(TextFormat("Kesulitan: %s  |  Kurs: %s", c.profile.difficulty, c.profile.currency_code),
                 rx + 16, ry + 112, 17, GOLD);
        DrawLine(rx + 16, ry + 142, rx + rw - 16, ry + 142, Color{70, 100, 140, 180});

        DrawText(TextFormat("Anggaran Awal : %d unit", c.economy.starting_budget_units),
                 rx + 16, ry + 156, 18, Color{140, 235, 175, 255});
        DrawText(TextFormat("Approval Awal : %d%%  |  Stabilitas: %d%%",
                            c.government.approval_initial, c.government.stability_initial),
                 rx + 16, ry + 186, 18, RAYWHITE);
        DrawText(TextFormat("Kursi Parlemen: %d / %d",
                            c.government.governing_coalition_seats, c.government.parliament_total_seats),
                 rx + 16, ry + 216, 17, LIGHTGRAY);
        DrawText(TextFormat("Jabatan: %s  |  Kementerian: %u",
                            c.profile.head_title, static_cast<unsigned>(c.government.ministry_count)),
                 rx + 16, ry + 246, 16, LIGHTGRAY);
        DrawText("(Angka permainan fiktif, bukan data resmi)",
                 rx + 16, ry + rh - 28, 14, Color{175, 190, 210, 210});
    }

    const ns::country::CountryData* active = session.active_country();
    const ns::country::UiRect& load_btn = ui_layout.load_button;
    const ns::country::UiRect& reroll_btn = ui_layout.reroll_name_button;
    const ns::country::UiRect& start_btn = ui_layout.start_button;

    const int info_w = static_cast<int>(load_btn.x) - x0 - 12;
    const int info_y = static_cast<int>(start_btn.y);
    const int info_h = static_cast<int>(start_btn.h);
    DrawRectangle(x0, info_y, info_w, info_h, Color{14, 24, 38, 225});
    DrawRectangleLines(x0, info_y, info_w, info_h, Color{85, 125, 175, 220});

    if (active != nullptr)
    {
        DrawText(TextFormat("%s: %s (%s)", active->profile.head_title, session.president_name, active->profile.name),
                 x0 + 14, info_y + 12, 20, GOLD);
        if (menu_status_msg != nullptr && menu_status_msg[0] != '\0')
        {
            DrawText(menu_status_msg, x0 + 14, info_y + 46, 16, YELLOW);
        }
        else
        {
            DrawText(TextFormat("Sapaan NPC: \"%s\"", session.npc_greeting), x0 + 14, info_y + 46, 16, RAYWHITE);
        }
    }

    DrawRectangle(static_cast<int>(load_btn.x), static_cast<int>(load_btn.y),
                  static_cast<int>(load_btn.w), static_cast<int>(load_btn.h),
                  save_summary.valid ? Color{46, 86, 134, 235} : Color{44, 52, 64, 195});
    DrawRectangleLines(static_cast<int>(load_btn.x), static_cast<int>(load_btn.y),
                       static_cast<int>(load_btn.w), static_cast<int>(load_btn.h),
                       save_summary.valid ? WHITE : Color{110, 125, 145, 200});
    DrawText("MUAT SIMPANAN", static_cast<int>(load_btn.x) + 16, static_cast<int>(load_btn.y) + 18, 20, RAYWHITE);
    DrawText(save_summary.valid
                 ? TextFormat("Slot1: %s%s", save_summary.country_id, save_summary.from_backup ? " (BAK)" : "")
                 : "Belum ada simpanan",
             static_cast<int>(load_btn.x) + 16, static_cast<int>(load_btn.y) + 48, 15,
             save_summary.valid ? GREEN : LIGHTGRAY);

    DrawRectangle(static_cast<int>(reroll_btn.x), static_cast<int>(reroll_btn.y),
                  static_cast<int>(reroll_btn.w), static_cast<int>(reroll_btn.h), Color{50, 76, 108, 230});
    DrawRectangleLines(static_cast<int>(reroll_btn.x), static_cast<int>(reroll_btn.y),
                       static_cast<int>(reroll_btn.w), static_cast<int>(reroll_btn.h), WHITE);
    DrawText("ACAK NAMA", static_cast<int>(reroll_btn.x) + 22, static_cast<int>(reroll_btn.y) + 18, 20, RAYWHITE);
    DrawText("DATA NEGARA", static_cast<int>(reroll_btn.x) + 22, static_cast<int>(reroll_btn.y) + 48, 15, LIGHTGRAY);

    DrawRectangle(static_cast<int>(start_btn.x), static_cast<int>(start_btn.y),
                  static_cast<int>(start_btn.w), static_cast<int>(start_btn.h), Color{42, 132, 82, 240});
    DrawRectangleLines(static_cast<int>(start_btn.x), static_cast<int>(start_btn.y),
                       static_cast<int>(start_btn.w), static_cast<int>(start_btn.h), WHITE);
    DrawText("MULAI MEMERINTAH", static_cast<int>(start_btn.x) + 18, static_cast<int>(start_btn.y) + 18, 22, RAYWHITE);
    DrawText("MASUK KE KOTA", static_cast<int>(start_btn.x) + 60, static_cast<int>(start_btn.y) + 50, 15, Color{220, 255, 230, 255});
}

void draw_city_top_hud(const ns::country::CountrySessionState& session,
                       const ns::country::CountrySelectLayout& ui_layout,
                       const ns::input::TouchLayout& touch_layout,
                       const ns::sim::GameSimulation& sim)
{
    const ns::country::UiRect& pause_btn = ui_layout.pause_menu_button;
    DrawRectangle(static_cast<int>(pause_btn.x), static_cast<int>(pause_btn.y),
                  static_cast<int>(pause_btn.w), static_cast<int>(pause_btn.h), Color{48, 62, 86, 215});
    DrawRectangleLines(static_cast<int>(pause_btn.x), static_cast<int>(pause_btn.y),
                       static_cast<int>(pause_btn.w), static_cast<int>(pause_btn.h), WHITE);
    DrawText("JEDA", static_cast<int>(pause_btn.x) + 26, static_cast<int>(pause_btn.y) + 18, 22, RAYWHITE);
    DrawText("MENU", static_cast<int>(pause_btn.x) + 30, static_cast<int>(pause_btn.y) + 48, 15, LIGHTGRAY);

    float hud_left = pause_btn.x + pause_btn.w + 8.0f;
    for (std::size_t i = 0; i < ui_layout.speed_button_count; ++i)
    {
        const ns::country::UiRect& sr = ui_layout.speed_buttons[i];
        const ns::country::TimeSpeedOption& opt = session.catalog.time_config.speeds[i];
        const bool active = (i == session.active_speed_index);
        DrawRectangle(static_cast<int>(sr.x), static_cast<int>(sr.y),
                      static_cast<int>(sr.w), static_cast<int>(sr.h),
                      active ? Color{55, 150, 105, 235} : Color{32, 46, 66, 200});
        DrawRectangleLines(static_cast<int>(sr.x), static_cast<int>(sr.y),
                           static_cast<int>(sr.w), static_cast<int>(sr.h),
                           active ? WHITE : Color{140, 175, 215, 220});
        DrawText(opt.label, static_cast<int>(sr.x) + 14, static_cast<int>(sr.y) + 18, 20, RAYWHITE);
        DrawText(TextFormat("%.0fx", static_cast<double>(opt.multiplier)),
                 static_cast<int>(sr.x) + 14, static_cast<int>(sr.y) + 48, 15, active ? YELLOW : LIGHTGRAY);
        hud_left = sr.x + sr.w + 10.0f;
    }

    // Center-top compact national KPI HUD bar (strictly clear of right-side DEBUG button)
    const int hx = static_cast<int>(hud_left);
    const int hy = static_cast<int>(touch_layout.safe_area.top);
    const int hw = std::max(260, static_cast<int>(touch_layout.debug_button.x) - hx - 12);
    const int hh = 80;
    DrawRectangle(hx, hy, hw, hh, Color{12, 20, 32, 220});
    DrawRectangleLines(hx, hy, hw, hh, Color{92, 136, 185, 235});

    const ns::country::CountryData* ac = session.active_country();
    const ns::sim::SimRuntimeState& st = sim.state();
    DrawText(TextFormat("%s  |  %s %s  |  Tgl %02d/%02d/%04d %02d:00",
                        (ac != nullptr) ? ac->profile.name : "-",
                        (ac != nullptr) ? ac->profile.head_title : "Presiden",
                        session.president_name,
                        st.day, st.month, st.year, st.hour),
             hx + 12, hy + 10, 18, GOLD);

    DrawText(TextFormat("Anggaran: %d (%+d/bln)  |  Approval: %d%% (%+d)  |  Stabilitas: %d%% (%+d)  |  Pajak: %d%%",
                        st.budget_units, st.last_monthly_net,
                        st.approval, st.last_approval_delta,
                        st.stability, st.last_stability_delta,
                        st.tax_rate_pct),
             hx + 12, hy + 42, 17, RAYWHITE);
}

void draw_debug_panel(const ns::core::Phase1AppState& state,
                      const ns::input::InputFrame& input,
                      const ns::input::TouchLayout& layout,
                      const ns::camera::OrbitCamera& orbit_cam,
                      const ns::character::PlayerController& player,
                      const ns::core::ModelBenchmarkState& bench,
                      const ns::country::CountrySessionState& session,
                      const ns::sim::GameSimulation& sim,
                      const FrameRenderStats& render_stats,
                      int screen_w,
                      int screen_h,
                      float raw_dt)
{
    const int x0 = static_cast<int>(layout.safe_area.left);
    const int y0 = static_cast<int>(layout.safe_area.top) + 92;
    const int fps = GetFPS();
    const float frame_ms = raw_dt * 1000.0f;
    const ns::country::CountryData* active_country = session.active_country();

    DrawRectangle(x0, y0, 740, 276, Color{10, 16, 26, 215});
    DrawRectangleLines(x0, y0, 740, 276, Color{80, 120, 170, 255});

    DrawText(TextFormat("NATION SIMULATOR DEBUG (%s)  |  %dx%d LANDSCAPE",
                        (active_country != nullptr) ? active_country->profile.id : "DEBUG",
                        screen_w, screen_h),
             x0 + 14, y0 + 10, 18, RAYWHITE);

    const bool budget_ok =
        (render_stats.draw_calls <= kBudgetMaxDrawCalls) &&
        (render_stats.triangles <= kBudgetMaxTriangles);
    DrawText(TextFormat("FPS: %d (%.1f ms)  |  Draw Calls: %d / %d  |  Triangles: %d / %d",
                        fps, static_cast<double>(frame_ms),
                        render_stats.draw_calls, kBudgetMaxDrawCalls,
                        render_stats.triangles, kBudgetMaxTriangles),
             x0 + 14, y0 + 36, 17, budget_ok ? GREEN : RED);

    DrawText(TextFormat("Lifecycle: %s (P=%u R=%u)  |  File R/W: %s (count=%u)",
                        state.paused ? "PAUSED" : "ACTIVE",
                        static_cast<unsigned>(state.pause_count),
                        static_cast<unsigned>(state.resume_count),
                        storage_status_label(state.storage_status),
                        static_cast<unsigned>(state.storage_counter)),
             x0 + 14, y0 + 62, 16, storage_status_color(state.storage_status));

    const ns::core::Vec3& ppos = player.position();
    DrawText(TextFormat("Pos: (%.1f, %.1f, %.1f) yaw=%.0f [%s]  |  Cam yaw=%.0f pitch=%.0f",
                        static_cast<double>(ppos.x), static_cast<double>(ppos.y), static_cast<double>(ppos.z),
                        static_cast<double>(player.facing_yaw_deg()),
                        locomotion_label(player.locomotion_state()),
                        static_cast<double>(orbit_cam.yaw_deg()),
                        static_cast<double>(orbit_cam.pitch_deg())),
             x0 + 14, y0 + 88, 16, SKYBLUE);

    const ns::sim::SimRuntimeState& st = sim.state();
    DrawText(TextFormat("Sim Days=%u Months=%u  |  RNG=0x%08X%08X",
                        static_cast<unsigned>(st.total_days_elapsed),
                        static_cast<unsigned>(st.total_months_elapsed),
                        static_cast<unsigned>(st.rng_state >> 32),
                        static_cast<unsigned>(st.rng_state & 0xFFFFFFFFULL)),
             x0 + 14, y0 + 114, 16, GOLD);

    DrawText(TextFormat("Input move=(%+.2f,%+.2f) look=(%+.1f,%+.1f) touches=%u",
                        static_cast<double>(input.move_vec.x), static_cast<double>(input.move_vec.y),
                        static_cast<double>(input.look_delta.x), static_cast<double>(input.look_delta.y),
                        static_cast<unsigned>(input.active_touch_count)),
             x0 + 14, y0 + 140, 16, LIGHTGRAY);

    DrawText("Phase 2 Debug tools remain active (R/W TEST, MODEL TEST). IQM fixed w/ IQM_COLOR + white tex.",
             x0 + 14, y0 + 168, 15, Color{180, 225, 195, 255});

    if (bench.active)
    {
        DrawText(TextFormat("ModelBench [%s] %s load=%.2fms tris=%d bones=%d N=%d",
                            ns::core::model_format_label(bench.format),
                            bench.load_attempted ? (bench.load_succeeded ? "OK" : "FAIL") : "IDLE",
                            bench.load_time_ms, bench.triangle_count, bench.bone_count, bench.instance_count),
                 x0 + 14, y0 + 198, 16, bench.load_succeeded ? GREEN : GOLD);
        if (bench.error_msg[0] != '\0')
        {
            DrawText(bench.error_msg, x0 + 14, y0 + 224, 15, RED);
        }
    }
}

} // namespace

int run_phase1_scene(ns::core::Phase1AppState& state)
{
    InitWindow(kTargetWidth, kTargetHeight, "NATION SIMULATOR");
    SetTargetFPS(kTargetFps);

    trigger_storage_test(state);

    ns::country::CountrySessionState country_session;
    const ns::country::ValidationResult catalog_res =
        ns::country::load_country_catalog(raylib_read_data_asset, nullptr, country_session.catalog);
    country_session.catalog_loaded = catalog_res.ok;
    if (catalog_res.ok)
    {
        country_session.initialize_from_catalog();
    }
    else
    {
        std::snprintf(country_session.load_error, sizeof(country_session.load_error), "%s", catalog_res.error);
        NS_LOG_E(kLogTag, "Country catalog load FAILED: %s", catalog_res.error);
    }

    ns::sim::SimulationConfig sim_config{};
    const ns::country::ValidationResult sim_cfg_res =
        ns::sim::load_sim_config(raylib_read_data_asset, nullptr, sim_config);
    if (!sim_cfg_res.ok)
    {
        NS_LOG_E(kLogTag, "Simulation config load FAILED: %s", sim_cfg_res.error);
    }

    CityRenderResources city_gfx;
    init_city_render_resources(city_gfx);

    ns::world::CityWorld city_world;
    ns::sim::GameSimulation game_sim;
    ModalUiState modal_ui{};
    ns::save::SaveHeaderSummary save_summary = ns::platform::peek_game_slot(1);
    char menu_status_msg[128]{};

    ns::camera::OrbitCamera orbit_camera;
    ns::character::PlayerController player;
    orbit_camera.reset(player.position());
    rlSetClipPlanes(static_cast<double>(orbit_camera.config().near_plane),
                    static_cast<double>(orbit_camera.config().far_plane));

    Camera3D rl_camera{};
    rl_camera.up = Vector3{0.0f, 1.0f, 0.0f};
    rl_camera.fovy = orbit_camera.config().fov_deg;
    rl_camera.projection = CAMERA_PERSPECTIVE;

    ns::input::RaylibInputAdapter input_adapter;
    TapEdgeDetector ui_tap_detector;
    bool debug_mode = false;
    ModelBenchRuntime bench_runtime;
    FrameRenderStats last_render_stats{};

    auto enter_city_for_country = [&](bool from_save, const ns::save::SaveSnapshot* snap) -> bool {
        const ns::country::CountryData* c = country_session.active_country();
        if (c == nullptr) return false;

        ns::world::CityMapData loaded_city{};
        const ns::country::ValidationResult cres = ns::world::load_city_map(
            raylib_read_data_asset, nullptr, c->profile.id, c->tier_info.default_city_id, loaded_city);
        if (!cres.ok)
        {
            std::snprintf(menu_status_msg, sizeof(menu_status_msg), "Gagal muat kota: %s", cres.error);
            NS_LOG_E(kLogTag, "%s", menu_status_msg);
            return false;
        }

        city_world.reset(loaded_city);
        rebuild_city_static_meshes(city_gfx, loaded_city);

        ns::character::CharacterConfig char_cfg{};
        char_cfg.arena_half_extent = std::max(24.0f, loaded_city.half_extent_m - 1.0f);
        player = ns::character::PlayerController(char_cfg);

        if (from_save && snap != nullptr)
        {
            country_session.name_seed = snap->name_seed;
            std::snprintf(country_session.president_name,
                          sizeof(country_session.president_name),
                          "%s",
                          snap->president_name);
            ns::country::format_npc_greeting(*c,
                                             country_session.president_name,
                                             country_session.npc_greeting,
                                             sizeof(country_session.npc_greeting));
            country_session.select_speed(snap->active_speed_index);
            game_sim.restore_state(sim_config, country_session.catalog.time_config, snap->sim);
            player.reset(snap->player_pos, snap->player_yaw_deg);
            orbit_camera.reset(player.position());
        }
        else
        {
            game_sim.initialize(sim_config, country_session.catalog.time_config, *c);
            player.reset(loaded_city.player_spawn, loaded_city.player_spawn_yaw_deg);
            orbit_camera.reset(player.position());
        }

        modal_ui = ModalUiState{};
        debug_mode = false;
        bench_runtime.state.active = false;
        unload_bench_model(bench_runtime);
        country_session.screen_mode = ns::country::GameScreenMode::Playing;
        ui_tap_detector.reset();
        return true;
    };

    while (!WindowShouldClose())
    {
        const bool focused = IsWindowFocused();
        ns::core::set_phase1_focus(state, focused);

        const int screen_w = GetScreenWidth();
        const int screen_h = GetScreenHeight();
        const ns::input::TouchLayout pre_layout = ns::input::TouchLayout::for_screen(
            static_cast<float>(screen_w), static_cast<float>(screen_h), input_adapter.safe_area());

        const ns::country::CountrySelectLayout ui_layout =
            ns::country::CountrySelectLayout::for_screen(
                static_cast<float>(screen_w),
                static_cast<float>(screen_h),
                pre_layout.safe_area.left,
                pre_layout.safe_area.top,
                pre_layout.safe_area.right,
                pre_layout.safe_area.bottom,
                country_session.catalog.country_count,
                country_session.catalog.time_config.speed_count);

        const bool in_playing = (country_session.screen_mode == ns::country::GameScreenMode::Playing);
        const bool in_debug_arena = (country_session.screen_mode == ns::country::GameScreenMode::DebugArena);
        const bool modal_open = (in_playing && modal_ui.kind != ActiveModalKind::None);

        ns::input::Rect blocked_rects[8]{};
        std::size_t blocked_count = 0;
        if (in_playing || in_debug_arena)
        {
            blocked_rects[blocked_count++] = ns::input::Rect{
                ui_layout.pause_menu_button.x, ui_layout.pause_menu_button.y,
                ui_layout.pause_menu_button.w, ui_layout.pause_menu_button.h};
            if (in_playing)
            {
                for (std::size_t i = 0; i < ui_layout.speed_button_count && blocked_count < 7; ++i)
                {
                    blocked_rects[blocked_count++] = ns::input::Rect{
                        ui_layout.speed_buttons[i].x, ui_layout.speed_buttons[i].y,
                        ui_layout.speed_buttons[i].w, ui_layout.speed_buttons[i].h};
                }
            }
            if (modal_open)
            {
                // Block entire screen from joystick/camera while a modal is open
                blocked_rects[0] = ns::input::Rect{
                    0.0f, 0.0f, static_cast<float>(screen_w), static_cast<float>(screen_h)};
                blocked_count = 1;
            }
        }

        const ns::input::InputFrame input = input_adapter.poll(
            focused,
            static_cast<float>(screen_w),
            static_cast<float>(screen_h),
            (in_playing || in_debug_arena) && !modal_open && debug_mode,
            (in_playing || in_debug_arena) && !modal_open && bench_runtime.state.active,
            blocked_rects,
            blocked_count);
        const ns::input::TouchLayout& layout = input_adapter.layout();

        float tap_x = 0.0f;
        float tap_y = 0.0f;
        if (!state.paused && ui_tap_detector.next_new_tap(input, tap_x, tap_y))
        {
            if (modal_open)
            {
                const ModalActionResult ma =
                    handle_modal_tap(modal_ui, city_world.map(), game_sim, layout, tap_x, tap_y);
                if (ma == ModalActionResult::SaveRequested)
                {
                    const ns::country::CountryData* ac = country_session.active_country();
                    ns::save::SaveSnapshot snap{};
                    snap.content_hash = ns::save::compute_content_hash(
                        country_session.catalog.country_count,
                        country_session.catalog.time_config.speed_count,
                        sim_config.bill_count);
                    snap.timestamp_unix = static_cast<std::uint64_t>(std::time(nullptr));
                    if (ac != nullptr)
                    {
                        std::snprintf(snap.country_id, sizeof(snap.country_id), "%s", ac->profile.id);
                    }
                    snap.active_speed_index = static_cast<std::uint32_t>(country_session.active_speed_index);
                    snap.name_seed = country_session.name_seed;
                    std::snprintf(snap.president_name, sizeof(snap.president_name), "%s", country_session.president_name);
                    snap.player_pos = player.position();
                    snap.player_yaw_deg = player.facing_yaw_deg();
                    snap.run_toggled = input.run_toggled;
                    snap.cam_yaw_deg = orbit_camera.yaw_deg();
                    snap.cam_pitch_deg = orbit_camera.pitch_deg();
                    snap.cam_dist = orbit_camera.desired_distance();
                    snap.sim = game_sim.state();

                    const ns::save::SaveResult sr = ns::platform::save_game_slot(1, snap);
                    modal_ui.feedback_ok = sr.ok;
                    if (sr.ok)
                    {
                        std::snprintf(modal_ui.feedback_msg, sizeof(modal_ui.feedback_msg),
                                      "Tersimpan aman! (Slot 1, CRC 0x%08X)",
                                      static_cast<unsigned>(sr.payload_crc32));
                        save_summary = ns::platform::peek_game_slot(1);
                    }
                    else
                    {
                        std::snprintf(modal_ui.feedback_msg, sizeof(modal_ui.feedback_msg),
                                      "Gagal menyimpan: %s", sr.error);
                    }
                }
                else if (ma == ModalActionResult::ReturnToCountrySelect)
                {
                    country_session.return_to_select();
                    save_summary = ns::platform::peek_game_slot(1);
                    menu_status_msg[0] = '\0';
                    ui_tap_detector.reset();
                }
            }
            else
            {
                const ns::country::CountryUiAction ui_act =
                    country_session.handle_tap(tap_x, tap_y, ui_layout);
                if (ui_act == ns::country::CountryUiAction::QuickDebug)
                {
                    player = ns::character::PlayerController(ns::character::CharacterConfig{});
                    player.reset(ns::core::Vec3{0.0f, 0.0f, 0.0f}, 0.0f);
                    orbit_camera.reset(player.position());
                    debug_mode = true;
                    ui_tap_detector.reset();
                }
                else if (ui_act == ns::country::CountryUiAction::StartGame)
                {
                    country_session.screen_mode = ns::country::GameScreenMode::CountrySelect;
                    enter_city_for_country(false, nullptr);
                }
                else if (ui_act == ns::country::CountryUiAction::LoadGame)
                {
                    ns::save::SaveSnapshot loaded_snap{};
                    const ns::save::SaveResult lr = ns::platform::load_game_slot(1, loaded_snap);
                    if (!lr.ok)
                    {
                        std::snprintf(menu_status_msg, sizeof(menu_status_msg), "Muat gagal: %s", lr.error);
                    }
                    else if (!country_session.select_country_by_id(loaded_snap.country_id))
                    {
                        std::snprintf(menu_status_msg, sizeof(menu_status_msg), "Negara %s tidak ada.", loaded_snap.country_id);
                    }
                    else
                    {
                        enter_city_for_country(true, &loaded_snap);
                    }
                }
                else if (ui_act == ns::country::CountryUiAction::OpenPauseMenu)
                {
                    modal_ui.kind = ActiveModalKind::PauseMenu;
                    modal_ui.feedback_msg[0] = '\0';
                }
                else if (ui_act == ns::country::CountryUiAction::ReturnToCountrySelect)
                {
                    bench_runtime.state.active = false;
                    unload_bench_model(bench_runtime);
                    save_summary = ns::platform::peek_game_slot(1);
                    ui_tap_detector.reset();
                }
            }
        }

        const float raw_dt = GetFrameTime();
        ns::core::step_phase1_state(state, raw_dt);

        if (country_session.screen_mode == ns::country::GameScreenMode::CountrySelect)
        {
            BeginDrawing();
            ClearBackground(Color{16, 26, 40, 255});
            draw_country_select_screen(
                country_session, ui_layout, layout, save_summary, menu_status_msg, screen_w, screen_h);
            EndDrawing();
            continue;
        }

        if (!state.paused && !modal_open && input.just_pressed(ns::input::InputButton::DebugToggle))
        {
            debug_mode = !debug_mode;
            if (!debug_mode && bench_runtime.state.active)
            {
                bench_runtime.state.active = false;
                unload_bench_model(bench_runtime);
                ns::core::reset_bench_load_metrics(bench_runtime.state);
            }
        }
        if (!state.paused && !modal_open && debug_mode &&
            input.just_pressed(ns::input::InputButton::StorageRetest))
        {
            trigger_storage_test(state);
        }
        if (!state.paused && !modal_open && debug_mode &&
            input.just_pressed(ns::input::InputButton::ModelTestToggle))
        {
            bench_runtime.state.active = !bench_runtime.state.active;
            if (!bench_runtime.state.active)
            {
                unload_bench_model(bench_runtime);
                ns::core::reset_bench_load_metrics(bench_runtime.state);
            }
        }
        if (!state.paused && !modal_open && debug_mode && bench_runtime.state.active)
        {
            if (input.just_pressed(ns::input::InputButton::ModelLoadGlb))
                load_bench_model(bench_runtime, ns::core::BenchModelFormat::Glb, city_gfx.white_tex);
            else if (input.just_pressed(ns::input::InputButton::ModelLoadIqm))
                load_bench_model(bench_runtime, ns::core::BenchModelFormat::Iqm, city_gfx.white_tex);
            if (input.just_pressed(ns::input::InputButton::ModelAnimToggle))
            {
                ns::core::toggle_bench_anim_clip(bench_runtime.state);
                bench_runtime.anim_time_sec = 0.0;
            }
            if (input.just_pressed(ns::input::InputButton::ModelCountDec))
                ns::core::step_bench_instance_count(bench_runtime.state, -1);
            if (input.just_pressed(ns::input::InputButton::ModelCountInc))
                ns::core::step_bench_instance_count(bench_runtime.state, +1);
        }

        int nearby_landmark = -1;
        if (in_playing)
        {
            nearby_landmark = city_world.find_nearby_landmark(player.position());
            if (!state.paused && !modal_open && nearby_landmark >= 0 &&
                input.just_pressed(ns::input::InputButton::Interact))
            {
                modal_ui.kind = ActiveModalKind::LandmarkDecision;
                modal_ui.active_landmark_index = static_cast<std::size_t>(nearby_landmark);
                modal_ui.feedback_msg[0] = '\0';
            }
        }

        float sim_dt = 0.0f;
        if (!state.paused && !modal_open)
        {
            sim_dt = std::min(raw_dt, ns::core::kMaxFrameDeltaSec);
            orbit_camera.apply_look_delta(input.look_delta.x, input.look_delta.y);
            const float wheel = GetMouseWheelMove();
            if (wheel != 0.0f) orbit_camera.adjust_zoom(-wheel * 0.6f);

            player.update(input.move_vec.x, input.move_vec.y, input.run_toggled, orbit_camera.yaw_deg(), sim_dt);
            if (in_playing)
            {
                ns::core::Vec3 clamped_pos = player.position();
                city_world.resolve_player_collision(clamped_pos, player.config().capsule_radius);
                player.set_position(clamped_pos);

                const ns::country::TimeSpeedOption* sp = country_session.active_speed();
                const float spd_mult = (sp != nullptr) ? sp->multiplier : 1.0f;
                game_sim.advance_frame(sim_dt, spd_mult);
                city_world.step_npcs(sim_dt * ((spd_mult > 0.0f) ? 1.0f : 0.0f));
                nearby_landmark = city_world.find_nearby_landmark(player.position());
            }
            orbit_camera.update(player.position(), sim_dt);
        }

        const ns::core::Vec3& cam_pos = orbit_camera.position();
        const ns::core::Vec3& cam_tgt = orbit_camera.target();
        rl_camera.position = Vector3{cam_pos.x, cam_pos.y, cam_pos.z};
        rl_camera.target = Vector3{cam_tgt.x, cam_tgt.y, cam_tgt.z};
        rl_camera.fovy = orbit_camera.config().fov_deg;

        FrameRenderStats frame_stats{};
        BeginDrawing();
        if (in_playing)
        {
            ClearBackground(to_rl(city_world.map().sky_color));
            BeginMode3D(rl_camera);
            render_city_world_3d(city_gfx,
                                 city_world,
                                 player,
                                 country_session.active_country(),
                                 nearby_landmark,
                                 input.is_down(ns::input::InputButton::Interact),
                                 sim_dt,
                                 state.paused || modal_open,
                                 frame_stats);
            if (debug_mode && bench_runtime.state.active)
            {
                draw_bench_models(bench_runtime, sim_dt, state.paused || modal_open, frame_stats);
            }
            EndMode3D();

            if (!modal_open)
            {
                draw_landmark_screen_labels(
                    city_world.map(), rl_camera, nearby_landmark, screen_w, screen_h);
            }
            draw_city_top_hud(country_session, ui_layout, layout, game_sim);
            if (!modal_open && !debug_mode)
            {
                draw_city_minimap(city_world, player, layout);
            }

            const char* interact_hint = (nearby_landmark >= 0)
                                            ? city_world.map().landmarks[nearby_landmark].short_tag
                                            : "";
            if (!modal_open)
            {
                draw_input_overlay(
                    input, layout, debug_mode, true, bench_runtime.state, interact_hint);
                if (nearby_landmark >= 0)
                {
                    const ns::world::LandmarkDef& lm = city_world.map().landmarks[nearby_landmark];
                    const char* prompt = TextFormat("Tekan INTERACT untuk membuka %s", lm.label);
                    const int pw = MeasureText(prompt, 20);
                    DrawRectangle((screen_w - pw) / 2 - 16, screen_h - static_cast<int>(layout.safe_area.bottom) - 52,
                                  pw + 32, 38, Color{14, 24, 36, 220});
                    DrawRectangleLines((screen_w - pw) / 2 - 16, screen_h - static_cast<int>(layout.safe_area.bottom) - 52,
                                       pw + 32, 38, GOLD);
                    DrawText(prompt, (screen_w - pw) / 2, screen_h - static_cast<int>(layout.safe_area.bottom) - 43, 20, GOLD);
                }
            }
            if (debug_mode && !modal_open)
            {
                draw_debug_panel(state, input, layout, orbit_camera, player, bench_runtime.state,
                                 country_session, game_sim, frame_stats, screen_w, screen_h, raw_dt);
            }
            if (modal_open)
            {
                ns::input::Rect modal_panel{};
                draw_active_modal(
                    modal_ui, city_world.map(), country_session, game_sim, layout, modal_panel);
            }
        }
        else // DebugArena (Phase 2 standalone sandbox)
        {
            ClearBackground(Color{24, 38, 58, 255});
            BeginMode3D(rl_camera);
            draw_debug_arena_props(frame_stats);
            draw_debug_capsule(player, input.is_down(ns::input::InputButton::Interact), frame_stats);
            draw_bench_models(bench_runtime, sim_dt, state.paused, frame_stats);

            rlPushMatrix();
            rlTranslatef(-4.0f, 1.0f, -4.0f);
            rlRotatef(state.cube_yaw_deg, 0.0f, 1.0f, 0.0f);
            rlRotatef(state.cube_pitch_deg, 1.0f, 0.0f, 0.0f);
            DrawCube(Vector3{0.0f, 0.0f, 0.0f}, 1.4f, 1.4f, 1.4f, Color{214, 96, 56, 255});
            DrawCubeWires(Vector3{0.0f, 0.0f, 0.0f}, 1.42f, 1.42f, 1.42f, RAYWHITE);
            rlPopMatrix();
            frame_stats.draw_calls += 2;
            frame_stats.triangles += 12;
            EndMode3D();

            draw_touch_button(ui_layout.pause_menu_button, "KEMBALI", "PILIH NEGARA",
                              false, Color{48, 62, 86, 215}, WHITE);
            draw_input_overlay(input, layout, debug_mode, true, bench_runtime.state, "");
            if (debug_mode)
            {
                draw_debug_panel(state, input, layout, orbit_camera, player, bench_runtime.state,
                                 country_session, game_sim, frame_stats, screen_w, screen_h, raw_dt);
            }
        }

        last_render_stats = frame_stats;
        (void)last_render_stats;
        EndDrawing();
    }

    unload_bench_model(bench_runtime);
    unload_city_render_resources(city_gfx);
    CloseWindow();
    return 0;
}

} // namespace ns::graphics
