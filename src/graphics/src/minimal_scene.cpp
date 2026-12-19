#include "ns/graphics/minimal_scene.hpp"

#include "ns/core/log.hpp"
#include "ns/platform/storage_test.hpp"

#include <raylib.h>
#include <rlgl.h>

namespace ns::graphics
{

namespace
{

constexpr const char* kLogTag = "NS_PHASE1";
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

} // namespace

int run_phase1_scene(ns::core::Phase1AppState& state)
{
    // Initialize with 1600x720 (width > height) so raylib's Android backend configures
    // landscape orientation consistently with AndroidManifest.xml (sensorLandscape).
    InitWindow(kTargetWidth, kTargetHeight, "NATION SIMULATOR - Phase 1");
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

    bool prev_touch_active = false;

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

        const bool touch_active = GetTouchPointCount() > 0;
        const bool tap_triggered =
            (touch_active && !prev_touch_active) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        prev_touch_active = touch_active;

        if (!state.paused && tap_triggered)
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

        const int screen_w = GetScreenWidth();
        const int screen_h = GetScreenHeight();
        const bool is_landscape = screen_w > screen_h;
        const int fps = GetFPS();
        const float frame_ms = raw_dt * 1000.0f;

        DrawRectangle(16, 16, 620, 178, Color{10, 16, 26, 200});
        DrawRectangleLines(16, 16, 620, 178, Color{80, 120, 170, 255});

        DrawText("NATION SIMULATOR  |  PHASE 1 (GLES 2.0 / ARMv7)", 32, 28, 22, RAYWHITE);
        DrawText(TextFormat("FPS: %d   Frame: %.1f ms", fps, static_cast<double>(frame_ms)),
                 32,
                 60,
                 22,
                 GREEN);
        DrawText(TextFormat("Screen: %dx%d (%s)",
                            screen_w,
                            screen_h,
                            is_landscape ? "LANDSCAPE OK" : "PORTRAIT ERROR"),
                 32,
                 90,
                 20,
                 is_landscape ? SKYBLUE : RED);
        DrawText(TextFormat("Lifecycle: %s  |  Pauses: %u  Resumes: %u",
                            state.paused ? "PAUSED" : "ACTIVE",
                            static_cast<unsigned>(state.pause_count),
                            static_cast<unsigned>(state.resume_count)),
                 32,
                 118,
                 20,
                 state.paused ? GOLD : RAYWHITE);
        DrawText(TextFormat("File R/W Test: %s (count=%u)  [Tap to re-test]",
                            storage_status_label(state.storage_status),
                            static_cast<unsigned>(state.storage_counter)),
                 32,
                 148,
                 20,
                 storage_status_color(state.storage_status));

        EndDrawing();
    }

    CloseWindow();
    NS_LOG_I(kLogTag, "Window closed cleanly");
    return 0;
}

} // namespace ns::graphics
