#include "ns/graphics/minimal_scene.hpp"

#include "ns/core/log.hpp"
#include "ns/input/raylib_input_adapter.hpp"
#include "ns/platform/storage_test.hpp"

#include <raylib.h>
#include <rlgl.h>

namespace ns::graphics
{

namespace
{

constexpr const char* kLogTag = "NS_PHASE2";
constexpr int kTargetWidth = 1600;
constexpr int kTargetHeight = 720;
constexpr int kTargetFps = 60;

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

    DrawText(label, rx + 14, ry + 18, 22, RAYWHITE);
    DrawText(sub_label, rx + 14, ry + 50, 18, highlighted ? YELLOW : LIGHTGRAY);
}

void draw_input_overlay(const ns::input::InputFrame& input,
                        const ns::input::TouchLayout& layout,
                        int screen_w,
                        int screen_h)
{
    const int split_x = static_cast<int>(static_cast<float>(screen_w) * layout.left_zone_ratio);
    DrawLine(split_x, 0, split_x, screen_h, Color{120, 165, 220, 70});
    DrawText("LEFT 40%: FLOATING JOYSTICK", 24, screen_h - 36, 18, Color{170, 205, 240, 180});
    DrawText("RIGHT 60%: CAMERA LOOK DRAG",
             split_x + 20,
             screen_h - 36,
             18,
             Color{170, 205, 240, 180});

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
        DrawCircle(kx, ky, 34.0f, Color{100, 210, 255, 210});
        DrawCircleLines(kx, ky, 34.0f, WHITE);
    }

    if (input.look_touch_id >= 0)
    {
        const int lx = static_cast<int>(input.look_touch_pos.x);
        const int ly = static_cast<int>(input.look_touch_pos.y);
        DrawCircle(lx, ly, 26.0f, Color{255, 190, 80, 90});
        DrawCircleLines(lx, ly, 26.0f, GOLD);
        DrawText(TextFormat("LOOK ID:%d", input.look_touch_id), lx + 30, ly - 10, 18, GOLD);
    }

    const bool interact_down = input.is_down(ns::input::InputButton::Interact);
    const bool run_on = input.run_toggled;
    const bool retest_down = input.is_down(ns::input::InputButton::StorageRetest);

    draw_touch_button(layout.interact_button,
                      "INTERACT",
                      interact_down ? "ACTIVE" : "TAP/HOLD",
                      interact_down,
                      Color{35, 70, 110, 190},
                      Color{65, 155, 230, 230});

    draw_touch_button(layout.run_button,
                      "RUN",
                      run_on ? "ON (TOGGLE)" : "OFF",
                      run_on,
                      Color{45, 75, 65, 190},
                      Color{55, 175, 110, 230});

    draw_touch_button(layout.retest_button,
                      "R/W TEST",
                      "RE-RUN FILE",
                      retest_down,
                      Color{70, 55, 40, 190},
                      Color{195, 130, 55, 230});
}

} // namespace

int run_phase1_scene(ns::core::Phase1AppState& state)
{
    // Initialize with 1600x720 (width > height) so raylib's Android backend configures
    // landscape orientation consistently with AndroidManifest.xml (sensorLandscape).
    InitWindow(kTargetWidth, kTargetHeight, "NATION SIMULATOR - Phase 2 Step 1");
    SetTargetFPS(kTargetFps);

    NS_LOG_I(kLogTag,
             "Window initialized: screen=%dx%d",
             GetScreenWidth(),
             GetScreenHeight());

    // Execute startup write/read verification test after InitWindow initializes AssetManager
    // and internalDataPath on Android.
    trigger_storage_test(state);

    Camera3D camera{};
    camera.position = Vector3{0.0f, 3.0f, 5.5f};
    camera.target = Vector3{0.0f, 0.5f, 0.0f};
    camera.up = Vector3{0.0f, 1.0f, 0.0f};
    camera.fovy = 60.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    ns::input::RaylibInputAdapter input_adapter;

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
            focused, static_cast<float>(screen_w), static_cast<float>(screen_h));
        const ns::input::TouchLayout& layout = input_adapter.layout();

        if (!state.paused && input.just_pressed(ns::input::InputButton::StorageRetest))
        {
            trigger_storage_test(state);
        }

        const float raw_dt = GetFrameTime();
        ns::core::step_phase1_state(state, raw_dt);

        BeginDrawing();
        ClearBackground(Color{22, 34, 52, 255});

        BeginMode3D(camera);
        DrawGrid(10, 1.0f);

        rlPushMatrix();
        rlTranslatef(0.0f, 1.0f, 0.0f);
        rlRotatef(state.cube_yaw_deg, 0.0f, 1.0f, 0.0f);
        rlRotatef(state.cube_pitch_deg, 1.0f, 0.0f, 0.0f);
        DrawCube(Vector3{0.0f, 0.0f, 0.0f}, 1.8f, 1.8f, 1.8f, Color{214, 96, 56, 255});
        DrawCubeWires(Vector3{0.0f, 0.0f, 0.0f}, 1.82f, 1.82f, 1.82f, RAYWHITE);
        rlPopMatrix();
        EndMode3D();

        draw_input_overlay(input, layout, screen_w, screen_h);

        const bool is_landscape = screen_w > screen_h;
        const int fps = GetFPS();
        const float frame_ms = raw_dt * 1000.0f;

        DrawRectangle(16, 16, 790, 292, Color{10, 16, 26, 205});
        DrawRectangleLines(16, 16, 790, 292, Color{80, 120, 170, 255});

        DrawText("NATION SIMULATOR  |  PHASE 2 STEP 1 (INPUT LAYER)", 30, 26, 20, RAYWHITE);
        DrawText(TextFormat("FPS: %d  |  Frame: %.1f ms  |  Screen: %dx%d (%s)",
                            fps,
                            static_cast<double>(frame_ms),
                            screen_w,
                            screen_h,
                            is_landscape ? "LANDSCAPE OK" : "PORTRAIT ERROR"),
                 30,
                 54,
                 18,
                 is_landscape ? GREEN : RED);
        DrawText(TextFormat("Lifecycle: %s (P=%u R=%u)  |  File R/W: %s (count=%u)",
                            state.paused ? "PAUSED" : "ACTIVE",
                            static_cast<unsigned>(state.pause_count),
                            static_cast<unsigned>(state.resume_count),
                            storage_status_label(state.storage_status),
                            static_cast<unsigned>(state.storage_counter)),
                 30,
                 80,
                 18,
                 storage_status_color(state.storage_status));

        DrawText(TextFormat("move_vec: (%+.2f, %+.2f)  |  look_delta: (%+.1f, %+.1f)",
                            static_cast<double>(input.move_vec.x),
                            static_cast<double>(input.move_vec.y),
                            static_cast<double>(input.look_delta.x),
                            static_cast<double>(input.look_delta.y)),
                 30,
                 114,
                 20,
                 SKYBLUE);
        DrawText(TextFormat("Interact: %s (count=%u)  |  Run: %s  |  JoyID=%d LookID=%d",
                            input.is_down(ns::input::InputButton::Interact) ? "DOWN" : "UP",
                            static_cast<unsigned>(input.interact_press_count),
                            input.run_toggled ? "ON" : "OFF",
                            input.joystick.active ? input.joystick.touch_id : -1,
                            input.look_touch_id),
                 30,
                 144,
                 18,
                 RAYWHITE);
        DrawText(TextFormat("Btns px: Interact=%.0fx%.0f@(%.0f,%.0f) Run=%.0fx%.0f@(%.0f,%.0f)",
                            static_cast<double>(layout.interact_button.w),
                            static_cast<double>(layout.interact_button.h),
                            static_cast<double>(layout.interact_button.x),
                            static_cast<double>(layout.interact_button.y),
                            static_cast<double>(layout.run_button.w),
                            static_cast<double>(layout.run_button.h),
                            static_cast<double>(layout.run_button.x),
                            static_cast<double>(layout.run_button.y)),
                 30,
                 172,
                 16,
                 LIGHTGRAY);

        DrawText(TextFormat("Active Touches (%u):",
                            static_cast<unsigned>(input.active_touch_count)),
                 30,
                 200,
                 18,
                 GOLD);
        for (std::size_t i = 0; i < 3 && i < input.active_touch_count; ++i)
        {
            const ns::input::TouchSample& ts = input.active_touches[i];
            DrawText(TextFormat("  #%u id=%d pos=(%.0f, %.0f)",
                                static_cast<unsigned>(i),
                                ts.id,
                                static_cast<double>(ts.x),
                                static_cast<double>(ts.y)),
                     30,
                     224 + static_cast<int>(i) * 24,
                     17,
                     GOLD);
        }
        if (input.active_touch_count == 0)
        {
            DrawText("  (none - touch left for joystick, right for look, or tap buttons)",
                     30,
                     224,
                     17,
                     GRAY);
        }

        EndDrawing();
    }

    CloseWindow();
    NS_LOG_I(kLogTag, "Window closed cleanly");
    return 0;
}

} // namespace ns::graphics
