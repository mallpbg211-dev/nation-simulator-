#include "ns/graphics/minimal_scene.hpp"

#include "ns/camera/orbit_camera.hpp"
#include "ns/character/player_controller.hpp"
#include "ns/core/log.hpp"
#include "ns/core/model_bench_state.hpp"
#include "ns/input/raylib_input_adapter.hpp"
#include "ns/platform/storage_test.hpp"

#include <raylib.h>
#include <rlgl.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>

namespace ns::graphics
{

namespace
{

constexpr const char* kLogTag = "NS_PHASE2";
constexpr int kTargetWidth = 1600;
constexpr int kTargetHeight = 720;
constexpr int kTargetFps = 60;

struct ModelBenchRuntime
{
    bool model_loaded = false;
    Model model{};
    ModelAnimation* anims = nullptr;
    int anim_count = 0;
    int anim_indices[2]{-1, -1}; // [0]=idle, [1]=walk
    double anim_time_sec = 0.0;
    ns::core::ModelBenchmarkState state{};
};

bool equals_ignore_case(const char* a, const char* b)
{
    if (a == nullptr || b == nullptr)
    {
        return false;
    }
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

    if (rt.model_loaded)
    {
        UnloadModel(rt.model);
    }
    rt.model = Model{};
    rt.model_loaded = false;
    rt.anim_indices[0] = -1;
    rt.anim_indices[1] = -1;
    rt.anim_time_sec = 0.0;
}

void load_bench_model(ModelBenchRuntime& rt, ns::core::BenchModelFormat fmt)
{
    unload_bench_model(rt);

    const char* fmt_label = ns::core::model_format_label(fmt);
    const char* asset_path = ns::core::model_asset_path(fmt);
    if (asset_path[0] == '\0')
    {
        ns::core::reset_bench_load_metrics(rt.state);
        return;
    }

    NS_LOG_I(kLogTag, "ModelBench: loading %s from APK asset '%s'", fmt_label, asset_path);
    const double t0 = GetTime();

    rt.model = LoadModel(asset_path);
    const int loaded_meshes = rt.model.meshCount;
    const int loaded_bones = rt.model.boneCount;
    if (!IsModelValid(rt.model) || loaded_meshes <= 0)
    {
        const double elapsed_ms = (GetTime() - t0) * 1000.0;
        if (rt.model.meshes != nullptr || rt.model.materials != nullptr)
        {
            UnloadModel(rt.model);
        }
        rt.model = Model{};
        NS_LOG_E(kLogTag,
                 "ModelBench FAIL (%s): LoadModel failed for '%s' (meshCount=%d, time=%.2fms)",
                 fmt_label,
                 asset_path,
                 loaded_meshes,
                 elapsed_ms);
        ns::core::set_bench_load_result(rt.state,
                                        fmt,
                                        false,
                                        elapsed_ms,
                                        loaded_meshes,
                                        0,
                                        0,
                                        loaded_bones,
                                        0,
                                        "LoadModel failed / invalid mesh");
        return;
    }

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
        const int reported_anims = rt.anim_count;
        NS_LOG_E(kLogTag,
                 "ModelBench FAIL (%s): LoadModelAnimations returned %d clips for '%s'",
                 fmt_label,
                 reported_anims,
                 asset_path);
        UnloadModel(rt.model);
        rt.model = Model{};
        rt.anims = nullptr;
        rt.anim_count = 0;
        ns::core::set_bench_load_result(rt.state,
                                        fmt,
                                        false,
                                        elapsed_ms,
                                        loaded_meshes,
                                        total_vertices,
                                        total_triangles,
                                        loaded_bones,
                                        0,
                                        "LoadModelAnimations returned 0 clips");
        return;
    }

    int valid_anim_count = 0;
    int idle_idx = -1;
    int walk_idx = -1;
    for (int i = 0; i < rt.anim_count; ++i)
    {
        const bool anim_valid = IsModelAnimationValid(rt.model, rt.anims[i]);
        NS_LOG_I(kLogTag,
                 "ModelBench (%s) clip[%d]='%s' frames=%d bones=%d valid=%d",
                 fmt_label,
                 i,
                 rt.anims[i].name,
                 rt.anims[i].frameCount,
                 rt.anims[i].boneCount,
                 anim_valid ? 1 : 0);
        if (anim_valid && rt.anims[i].frameCount > 0)
        {
            ++valid_anim_count;
            if (idle_idx < 0 && equals_ignore_case(rt.anims[i].name, "idle"))
            {
                idle_idx = i;
            }
            if (walk_idx < 0 && equals_ignore_case(rt.anims[i].name, "walk"))
            {
                walk_idx = i;
            }
        }
    }

    if (valid_anim_count <= 0)
    {
        const int loaded_anims = rt.anim_count;
        NS_LOG_E(kLogTag,
                 "ModelBench FAIL (%s): No valid animations matched skeleton (bones=%d)",
                 fmt_label,
                 loaded_bones);
        UnloadModelAnimations(rt.anims, rt.anim_count);
        UnloadModel(rt.model);
        rt.anims = nullptr;
        rt.anim_count = 0;
        rt.model = Model{};
        ns::core::set_bench_load_result(rt.state,
                                        fmt,
                                        false,
                                        elapsed_ms,
                                        loaded_meshes,
                                        total_vertices,
                                        total_triangles,
                                        loaded_bones,
                                        loaded_anims,
                                        "IsModelAnimationValid failed");
        return;
    }

    rt.anim_indices[0] = (idle_idx >= 0) ? idle_idx : 0;
    rt.anim_indices[1] = (walk_idx >= 0) ? walk_idx : ((rt.anim_count > 1) ? 1 : 0);
    rt.model_loaded = true;
    rt.anim_time_sec = 0.0;

    ns::core::set_bench_load_result(rt.state,
                                    fmt,
                                    true,
                                    elapsed_ms,
                                    rt.model.meshCount,
                                    total_vertices,
                                    total_triangles,
                                    rt.model.boneCount,
                                    rt.anim_count,
                                    "");
    const int active_clip =
        rt.anim_indices[(rt.state.clip == ns::core::BenchAnimClip::Walk) ? 1 : 0];
    rt.state.current_anim_frames = rt.anims[active_clip].frameCount;

    NS_LOG_I(kLogTag,
             "ModelBench PASS: fmt=%s time=%.2fms meshes=%d verts=%d tris=%d bones=%d anims=%d",
             fmt_label,
             elapsed_ms,
             rt.state.mesh_count,
             rt.state.vertex_count,
             rt.state.triangle_count,
             rt.state.bone_count,
             rt.state.anim_count);
}

const char* storage_status_label(ns::core::StorageTestStatus status)
{
    switch (status)
    {
        case ns::core::StorageTestStatus::NotRun:
            return "NOT RUN";
        case ns::core::StorageTestStatus::Passed:
            return "PASS";
        case ns::core::StorageTestStatus::Failed:
            return "FAIL";
    }
    return "UNKNOWN";
}

Color storage_status_color(ns::core::StorageTestStatus status)
{
    switch (status)
    {
        case ns::core::StorageTestStatus::NotRun:
            return LIGHTGRAY;
        case ns::core::StorageTestStatus::Passed:
            return GREEN;
        case ns::core::StorageTestStatus::Failed:
            return RED;
    }
    return LIGHTGRAY;
}

const char* locomotion_label(ns::character::LocomotionState state)
{
    switch (state)
    {
        case ns::character::LocomotionState::Idle:
            return "IDLE";
        case ns::character::LocomotionState::Walk:
            return "WALK";
        case ns::character::LocomotionState::Run:
            return "RUN";
    }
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

    const Color fill = highlighted ? active_color : base_color;
    DrawRectangle(rx, ry, rw, rh, fill);
    DrawRectangleLines(rx, ry, rw, rh, highlighted ? WHITE : Color{180, 205, 235, 255});

    DrawText(label, rx + 12, ry + 16, 20, RAYWHITE);
    DrawText(sub_label, rx + 12, ry + 46, 16, highlighted ? YELLOW : LIGHTGRAY);
}

void draw_environment_props()
{
    // Flat ground plane + grid (Phase 2 test floor)
    DrawPlane(Vector3{0.0f, 0.0f, 0.0f}, Vector2{48.0f, 48.0f}, Color{46, 62, 78, 255});
    DrawGrid(48, 1.0f);

    // Reference pillars so camera orbit parallax and walk/run speeds are clearly visible.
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
        DrawCubeWires(pillars[i], 1.22f, 2.52f, 1.22f, Color{220, 230, 240, 180});
    }
}

void draw_character_capsule(const ns::character::PlayerController& player, bool interact_active)
{
    const ns::core::Vec3& pos = player.position();
    const ns::character::CharacterConfig& cfg = player.config();
    const float r = cfg.capsule_radius;
    const float h = cfg.capsule_height;

    // Ground blob shadow (ENGINE_AND_RENDERING.md ES2 baseline)
    DrawCylinder(Vector3{pos.x, cfg.floor_y + 0.005f, pos.z},
                 r * 1.2f,
                 r * 1.2f,
                 0.01f,
                 16,
                 Color{12, 16, 24, 135});

    Color body_color = Color{76, 154, 214, 255};
    if (player.locomotion_state() == ns::character::LocomotionState::Run)
    {
        body_color = Color{78, 196, 134, 255};
    }
    if (interact_active)
    {
        body_color = Color{240, 188, 72, 255};
    }

    rlPushMatrix();
    rlTranslatef(pos.x, pos.y, pos.z);
    // Right-handed Y-up rotation matching yaw=0 -> -Z, +90 -> +X.
    rlRotatef(-player.facing_yaw_deg(), 0.0f, 1.0f, 0.0f);

    DrawCapsule(Vector3{0.0f, r, 0.0f},
                Vector3{0.0f, h - r, 0.0f},
                r,
                12,
                6,
                body_color);
    DrawCapsuleWires(Vector3{0.0f, r, 0.0f},
                     Vector3{0.0f, h - r, 0.0f},
                     r,
                     12,
                     6,
                     RAYWHITE);

    // Forward facing visor so character rotation smoothing is clearly visible.
    DrawCube(Vector3{0.0f, h - 0.34f, -r + 0.03f},
             0.36f,
             0.14f,
             0.16f,
             interact_active ? RED : GOLD);
    rlPopMatrix();
}

void draw_bench_models(ModelBenchRuntime& rt, float sim_dt, bool paused)
{
    if (!rt.state.active || !rt.model_loaded || rt.anim_count <= 0)
    {
        return;
    }

    const int clip_slot = (rt.state.clip == ns::core::BenchAnimClip::Walk) ? 1 : 0;
    const int anim_idx = rt.anim_indices[clip_slot];
    if (anim_idx < 0 || anim_idx >= rt.anim_count)
    {
        return;
    }

    const ModelAnimation& anim = rt.anims[anim_idx];
    rt.state.current_anim_frames = anim.frameCount;
    if (anim.frameCount <= 0)
    {
        return;
    }

    if (!paused)
    {
        rt.anim_time_sec += static_cast<double>(sim_dt);
    }

    // Test clips span a 1.0 second loop regardless of frameCount (30 for IQM, ~60 for GLB).
    const double wrapped_sec = std::fmod(rt.anim_time_sec, 1.0);
    const int frame_idx =
        static_cast<int>(wrapped_sec * static_cast<double>(anim.frameCount)) % anim.frameCount;

    const Color tint = (rt.state.format == ns::core::BenchModelFormat::Glb)
                           ? Color{210, 228, 248, 255}
                           : Color{242, 222, 196, 255};

    for (int i = 0; i < rt.state.instance_count; ++i)
    {
        // Note: raylib ES2 performs CPU skinning + rlUpdateVertexBuffer in UpdateModelAnimation.
        UpdateModelAnimation(rt.model, anim, frame_idx);
        const ns::core::Vec3 p =
            ns::core::compute_bench_instance_position(i, rt.state.instance_count);
        DrawModel(rt.model, Vector3{p.x, p.y, p.z}, 1.0f, tint);
    }
}

void draw_input_overlay(const ns::input::InputFrame& input,
                        const ns::input::TouchLayout& layout,
                        bool debug_mode,
                        const ns::core::ModelBenchmarkState& bench)
{
    if (input.joystick.active)
    {
        const int ox = static_cast<int>(input.joystick.origin_x);
        const int oy = static_cast<int>(input.joystick.origin_y);
        const int kx = static_cast<int>(input.joystick.knob_x);
        const int ky = static_cast<int>(input.joystick.knob_y);

        DrawCircle(ox, oy, input.joystick.radius, Color{40, 95, 160, 75});
        DrawCircleLines(ox, oy, input.joystick.radius, Color{140, 210, 255, 220});
        DrawCircleLines(ox,
                        oy,
                        input.joystick.radius * layout.joystick_deadzone,
                        Color{255, 255, 255, 120});
        DrawLine(ox, oy, kx, ky, Color{140, 230, 255, 220});
        DrawCircle(kx, ky, 32.0f, Color{100, 210, 255, 210});
        DrawCircleLines(kx, ky, 32.0f, WHITE);
    }

    if (debug_mode && input.look_touch_id >= 0)
    {
        const int lx = static_cast<int>(input.look_touch_pos.x);
        const int ly = static_cast<int>(input.look_touch_pos.y);
        DrawCircle(lx, ly, 24.0f, Color{255, 190, 80, 90});
        DrawCircleLines(lx, ly, 24.0f, GOLD);
        DrawText(TextFormat("LOOK ID:%d", input.look_touch_id), lx + 28, ly - 10, 16, GOLD);
    }

    const bool interact_down = input.is_down(ns::input::InputButton::Interact);
    const bool run_on = input.run_toggled;
    const bool retest_down = input.is_down(ns::input::InputButton::StorageRetest);
    const bool debug_down = input.is_down(ns::input::InputButton::DebugToggle);

    draw_touch_button(layout.interact_button,
                      "INTERACT",
                      interact_down ? "ACTIVE" : "ACTION",
                      interact_down,
                      Color{35, 70, 110, 185},
                      Color{65, 155, 230, 230});

    draw_touch_button(layout.run_button,
                      "RUN",
                      run_on ? "ON (4.0m/s)" : "OFF (1.6m/s)",
                      run_on,
                      Color{45, 75, 65, 185},
                      Color{55, 175, 110, 230});

    draw_touch_button(layout.debug_button,
                      "DEBUG",
                      debug_mode ? "HIDE" : "SHOW",
                      debug_down || debug_mode,
                      Color{52, 60, 74, 185},
                      Color{110, 130, 165, 225});

    if (debug_mode)
    {
        draw_touch_button(layout.retest_button,
                          "R/W TEST",
                          "RE-RUN FILE",
                          retest_down,
                          Color{70, 55, 40, 195},
                          Color{195, 130, 55, 235});

        draw_touch_button(layout.model_test_button,
                          "MODEL TEST",
                          bench.active ? "CLOSE" : "GLB / IQM",
                          bench.active || input.is_down(ns::input::InputButton::ModelTestToggle),
                          Color{55, 52, 84, 195},
                          Color{120, 105, 195, 235});

        if (bench.active)
        {
            const bool is_glb = (bench.format == ns::core::BenchModelFormat::Glb);
            const bool is_iqm = (bench.format == ns::core::BenchModelFormat::Iqm);
            draw_touch_button(layout.model_anim_button,
                              "ANIM CLIP",
                              (bench.clip == ns::core::BenchAnimClip::Walk) ? "WALK" : "IDLE",
                              bench.clip == ns::core::BenchAnimClip::Walk,
                              Color{48, 72, 92, 200},
                              Color{72, 148, 196, 235});

            draw_touch_button(layout.model_glb_button,
                              "LOAD GLB",
                              is_glb ? "ACTIVE" : "TEST .glb",
                              is_glb || input.is_down(ns::input::InputButton::ModelLoadGlb),
                              Color{44, 68, 94, 200},
                              Color{70, 145, 215, 235});

            draw_touch_button(layout.model_iqm_button,
                              "LOAD IQM",
                              is_iqm ? "ACTIVE" : "TEST .iqm",
                              is_iqm || input.is_down(ns::input::InputButton::ModelLoadIqm),
                              Color{84, 64, 44, 200},
                              Color{196, 135, 65, 235});

            draw_touch_button(layout.model_dec_button,
                              "- COUNT",
                              TextFormat("N=%d", bench.instance_count),
                              input.is_down(ns::input::InputButton::ModelCountDec),
                              Color{74, 48, 52, 200},
                              Color{175, 85, 92, 235});

            draw_touch_button(layout.model_inc_button,
                              "+ COUNT",
                              TextFormat("N=%d", bench.instance_count),
                              input.is_down(ns::input::InputButton::ModelCountInc),
                              Color{45, 78, 58, 200},
                              Color{68, 175, 112, 235});
        }
    }
}

void draw_hud(const ns::core::Phase1AppState& state,
              const ns::input::InputFrame& input,
              const ns::input::TouchLayout& layout,
              const ns::camera::OrbitCamera& orbit_cam,
              const ns::character::PlayerController& player,
              const ns::core::ModelBenchmarkState& bench,
              int screen_w,
              int screen_h,
              float raw_dt,
              bool debug_mode)
{
    const int x0 = static_cast<int>(layout.safe_area.left);
    const int y0 = static_cast<int>(layout.safe_area.top);
    const int fps = GetFPS();
    const float frame_ms = raw_dt * 1000.0f;

    if (!debug_mode)
    {
        DrawRectangle(x0, y0, 380, 56, Color{10, 16, 26, 175});
        DrawRectangleLines(x0, y0, 380, 56, Color{80, 120, 170, 200});
        DrawText(TextFormat("FPS: %d  |  %s %.1f m/s",
                            fps,
                            locomotion_label(player.locomotion_state()),
                            static_cast<double>(player.current_speed_mps())),
                 x0 + 14,
                 y0 + 16,
                 22,
                 RAYWHITE);
        return;
    }

    // Collapsible compact debug panel inside safe area
    const bool is_landscape = screen_w > screen_h;
    DrawRectangle(x0, y0, 740, 272, Color{10, 16, 26, 205});
    DrawRectangleLines(x0, y0, 740, 272, Color{80, 120, 170, 255});

    DrawText("NATION SIMULATOR  |  PHASE 2 DEBUG", x0 + 14, y0 + 10, 18, RAYWHITE);
    DrawText(TextFormat("FPS: %d (%.1f ms)  |  %dx%d (%s)",
                        fps,
                        static_cast<double>(frame_ms),
                        screen_w,
                        screen_h,
                        is_landscape ? "LANDSCAPE" : "PORTRAIT"),
             x0 + 14,
             y0 + 36,
             17,
             is_landscape ? GREEN : RED);
    DrawText(TextFormat("Lifecycle: %s (P=%u R=%u)  |  File R/W: %s (count=%u)",
                        state.paused ? "PAUSED" : "ACTIVE",
                        static_cast<unsigned>(state.pause_count),
                        static_cast<unsigned>(state.resume_count),
                        storage_status_label(state.storage_status),
                        static_cast<unsigned>(state.storage_counter)),
             x0 + 14,
             y0 + 60,
             17,
             storage_status_color(state.storage_status));

    const ns::core::Vec3& cpos = orbit_cam.position();
    DrawText(TextFormat("Cam: yaw=%.1f pitch=%.1f dist=%.2f/%.2f hit=%s (FOV=%.0f near=%.1f)",
                        static_cast<double>(orbit_cam.yaw_deg()),
                        static_cast<double>(orbit_cam.pitch_deg()),
                        static_cast<double>(orbit_cam.effective_distance()),
                        static_cast<double>(orbit_cam.desired_distance()),
                        orbit_cam.floor_collided() ? "YES" : "NO",
                        static_cast<double>(orbit_cam.config().fov_deg),
                        static_cast<double>(orbit_cam.config().near_plane)),
             x0 + 14,
             y0 + 88,
             17,
             SKYBLUE);
    DrawText(TextFormat("CamPos: (%.2f, %.2f, %.2f)",
                        static_cast<double>(cpos.x),
                        static_cast<double>(cpos.y),
                        static_cast<double>(cpos.z)),
             x0 + 14,
             y0 + 112,
             16,
             LIGHTGRAY);

    const ns::core::Vec3& ppos = player.position();
    DrawText(TextFormat("Char: pos=(%.2f, %.2f, %.2f) yaw=%.1f speed=%.2f m/s [%s]",
                        static_cast<double>(ppos.x),
                        static_cast<double>(ppos.y),
                        static_cast<double>(ppos.z),
                        static_cast<double>(player.facing_yaw_deg()),
                        static_cast<double>(player.current_speed_mps()),
                        locomotion_label(player.locomotion_state())),
             x0 + 14,
             y0 + 138,
             17,
             Color{130, 235, 175, 255});

    DrawText(TextFormat("Input: move=(%+.2f,%+.2f) look=(%+.1f,%+.1f) Safe(R=%.0f,B=%.0f)",
                        static_cast<double>(input.move_vec.x),
                        static_cast<double>(input.move_vec.y),
                        static_cast<double>(input.look_delta.x),
                        static_cast<double>(input.look_delta.y),
                        static_cast<double>(layout.safe_area.right),
                        static_cast<double>(layout.safe_area.bottom)),
             x0 + 14,
             y0 + 166,
             16,
             RAYWHITE);

    DrawText(TextFormat("Active Touches (%u) | Interact=%u | Run=%s",
                        static_cast<unsigned>(input.active_touch_count),
                        static_cast<unsigned>(input.interact_press_count),
                        input.run_toggled ? "ON" : "OFF"),
             x0 + 14,
             y0 + 192,
             16,
             GOLD);

    for (std::size_t i = 0; i < 2 && i < input.active_touch_count; ++i)
    {
        const ns::input::TouchSample& ts = input.active_touches[i];
        DrawText(TextFormat("  #%u id=%d (%.0f, %.0f)",
                            static_cast<unsigned>(i),
                            ts.id,
                            static_cast<double>(ts.x),
                            static_cast<double>(ts.y)),
                 x0 + 14,
                 y0 + 216 + static_cast<int>(i) * 22,
                 16,
                 GOLD);
    }

    if (bench.active)
    {
        const int by = y0 + 280;
        DrawRectangle(x0, by, 740, 188, Color{14, 20, 34, 220});
        DrawRectangleLines(x0, by, 740, 188, Color{130, 115, 210, 255});

        DrawText("STEP 4 MODEL BENCHMARK  (ES2: CPU Skinning + rlUpdateVertexBuffer)",
                 x0 + 14,
                 by + 10,
                 17,
                 Color{200, 190, 255, 255});

        const char* status_str = !bench.load_attempted
                                     ? "IDLE - Tap LOAD GLB or LOAD IQM"
                                     : (bench.load_succeeded ? "SUCCESS" : "FAILED (see logcat)");
        const Color status_col = !bench.load_attempted
                                     ? LIGHTGRAY
                                     : (bench.load_succeeded ? GREEN : RED);

        DrawText(TextFormat("Format: %s  |  Status: %s",
                            ns::core::model_format_label(bench.format),
                            status_str),
                 x0 + 14,
                 by + 36,
                 17,
                 status_col);

        DrawText(TextFormat("Load: %.2f ms  |  Meshes: %d  |  Bones: %d  |  Anims: %d",
                            bench.load_time_ms,
                            bench.mesh_count,
                            bench.bone_count,
                            bench.anim_count),
                 x0 + 14,
                 by + 64,
                 16,
                 RAYWHITE);

        DrawText(TextFormat("Verts: %d  |  Tris: %d  |  Clip: %s (%d frames)",
                            bench.vertex_count,
                            bench.triangle_count,
                            ns::core::anim_clip_label(bench.clip),
                            bench.current_anim_frames),
                 x0 + 14,
                 by + 90,
                 16,
                 SKYBLUE);

        const Color fps_col = (fps >= 30) ? GREEN : RED;
        DrawText(TextFormat("Instances: %d (1/5/10/20)  |  FPS: %d (%.1f ms)",
                            bench.instance_count,
                            fps,
                            static_cast<double>(frame_ms)),
                 x0 + 14,
                 by + 118,
                 18,
                 fps_col);

        if (bench.error_msg[0] != '\0')
        {
            DrawText(TextFormat("Error: %s", bench.error_msg), x0 + 14, by + 148, 16, RED);
        }
        else
        {
            DrawText("Use +/- COUNT to test 1/5/10/20 simultaneous animated instances",
                     x0 + 14,
                     by + 148,
                     15,
                     LIGHTGRAY);
        }
    }
}

} // namespace

int run_phase1_scene(ns::core::Phase1AppState& state)
{
    InitWindow(kTargetWidth, kTargetHeight, "NATION SIMULATOR - Phase 2");
    SetTargetFPS(kTargetFps);

    NS_LOG_I(kLogTag,
             "Window initialized: screen=%dx%d",
             GetScreenWidth(),
             GetScreenHeight());

    // Preserve Phase 1 startup storage round-trip verification.
    trigger_storage_test(state);

    ns::camera::OrbitCamera orbit_camera;
    ns::character::PlayerController player;
    orbit_camera.reset(player.position());

    // Apply near/far clip planes (near = 0.3 per INPUT_AND_CAMERA.md).
    rlSetClipPlanes(static_cast<double>(orbit_camera.config().near_plane),
                    static_cast<double>(orbit_camera.config().far_plane));

    Camera3D rl_camera{};
    rl_camera.up = Vector3{0.0f, 1.0f, 0.0f};
    rl_camera.fovy = orbit_camera.config().fov_deg;
    rl_camera.projection = CAMERA_PERSPECTIVE;

    ns::input::RaylibInputAdapter input_adapter;
    bool debug_mode = false;
    ModelBenchRuntime bench_runtime;

    while (!WindowShouldClose())
    {
        const bool focused = IsWindowFocused();
        if (ns::core::set_phase1_focus(state, focused))
        {
            NS_LOG_I(kLogTag,
                     "Lifecycle focus=%d paused=%d (pauses=%u resumes=%u)",
                     focused ? 1 : 0,
                     state.paused ? 1 : 0,
                     static_cast<unsigned>(state.pause_count),
                     static_cast<unsigned>(state.resume_count));
        }

        const int screen_w = GetScreenWidth();
        const int screen_h = GetScreenHeight();
        const ns::input::InputFrame input = input_adapter.poll(
            focused,
            static_cast<float>(screen_w),
            static_cast<float>(screen_h),
            debug_mode,
            bench_runtime.state.active);
        const ns::input::TouchLayout& layout = input_adapter.layout();

        if (!state.paused && input.just_pressed(ns::input::InputButton::DebugToggle))
        {
            debug_mode = !debug_mode;
            if (!debug_mode && bench_runtime.state.active)
            {
                bench_runtime.state.active = false;
                unload_bench_model(bench_runtime);
                ns::core::reset_bench_load_metrics(bench_runtime.state);
            }
        }
        if (!state.paused && debug_mode &&
            input.just_pressed(ns::input::InputButton::StorageRetest))
        {
            trigger_storage_test(state);
        }
        if (!state.paused && debug_mode &&
            input.just_pressed(ns::input::InputButton::ModelTestToggle))
        {
            bench_runtime.state.active = !bench_runtime.state.active;
            if (!bench_runtime.state.active)
            {
                unload_bench_model(bench_runtime);
                ns::core::reset_bench_load_metrics(bench_runtime.state);
            }
        }
        if (!state.paused && debug_mode && bench_runtime.state.active)
        {
            if (input.just_pressed(ns::input::InputButton::ModelLoadGlb))
            {
                load_bench_model(bench_runtime, ns::core::BenchModelFormat::Glb);
            }
            else if (input.just_pressed(ns::input::InputButton::ModelLoadIqm))
            {
                load_bench_model(bench_runtime, ns::core::BenchModelFormat::Iqm);
            }
            if (input.just_pressed(ns::input::InputButton::ModelAnimToggle))
            {
                ns::core::toggle_bench_anim_clip(bench_runtime.state);
                bench_runtime.anim_time_sec = 0.0;
            }
            if (input.just_pressed(ns::input::InputButton::ModelCountDec))
            {
                ns::core::step_bench_instance_count(bench_runtime.state, -1);
                NS_LOG_I(kLogTag, "ModelBench instances=%d", bench_runtime.state.instance_count);
            }
            if (input.just_pressed(ns::input::InputButton::ModelCountInc))
            {
                ns::core::step_bench_instance_count(bench_runtime.state, +1);
                NS_LOG_I(kLogTag, "ModelBench instances=%d", bench_runtime.state.instance_count);
            }
        }

        const float raw_dt = GetFrameTime();
        ns::core::step_phase1_state(state, raw_dt);

        float sim_dt = 0.0f;
        if (!state.paused)
        {
            sim_dt = std::min(raw_dt, ns::core::kMaxFrameDeltaSec);
            orbit_camera.apply_look_delta(input.look_delta.x, input.look_delta.y);
            const float wheel = GetMouseWheelMove();
            if (wheel != 0.0f)
            {
                orbit_camera.adjust_zoom(-wheel * 0.6f);
            }

            player.update(input.move_vec.x,
                          input.move_vec.y,
                          input.run_toggled,
                          orbit_camera.yaw_deg(),
                          sim_dt);
            orbit_camera.update(player.position(), sim_dt);
        }

        const ns::core::Vec3& cam_pos = orbit_camera.position();
        const ns::core::Vec3& cam_tgt = orbit_camera.target();
        rl_camera.position = Vector3{cam_pos.x, cam_pos.y, cam_pos.z};
        rl_camera.target = Vector3{cam_tgt.x, cam_tgt.y, cam_tgt.z};
        rl_camera.fovy = orbit_camera.config().fov_deg;

        BeginDrawing();
        ClearBackground(Color{24, 38, 58, 255});

        BeginMode3D(rl_camera);
        draw_environment_props();
        draw_character_capsule(player, input.is_down(ns::input::InputButton::Interact));
        draw_bench_models(bench_runtime, sim_dt, state.paused);

        // Phase 1 rotating cube retained in Debug mode, offset from character spawn.
        if (debug_mode)
        {
            rlPushMatrix();
            rlTranslatef(-4.0f, 1.0f, -4.0f);
            rlRotatef(state.cube_yaw_deg, 0.0f, 1.0f, 0.0f);
            rlRotatef(state.cube_pitch_deg, 1.0f, 0.0f, 0.0f);
            DrawCube(Vector3{0.0f, 0.0f, 0.0f}, 1.4f, 1.4f, 1.4f, Color{214, 96, 56, 255});
            DrawCubeWires(Vector3{0.0f, 0.0f, 0.0f}, 1.42f, 1.42f, 1.42f, RAYWHITE);
            rlPopMatrix();
        }
        EndMode3D();

        draw_input_overlay(input, layout, debug_mode, bench_runtime.state);
        draw_hud(state,
                 input,
                 layout,
                 orbit_camera,
                 player,
                 bench_runtime.state,
                 screen_w,
                 screen_h,
                 raw_dt,
                 debug_mode);

        EndDrawing();
    }

    unload_bench_model(bench_runtime);
    CloseWindow();
    NS_LOG_I(kLogTag, "Window closed cleanly");
    return 0;
}

} // namespace ns::graphics
