#pragma once

#include <cstddef>
#include <cstdint>

namespace ns::input
{

constexpr std::size_t kMaxTouchSamples = 8;

struct Vec2
{
    float x = 0.0f;
    float y = 0.0f;
};

struct Rect
{
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;

    bool contains(float px, float py) const;
};

struct SafeAreaInsets
{
    // Default safe-area margins in 1600x720 reference coordinates to keep controls clear
    // of Android navigation bars and rounded screen corners.
    float left = 24.0f;
    float top = 24.0f;
    float right = 96.0f;
    float bottom = 64.0f;
};

struct TouchSample
{
    std::int32_t id = -1;
    float x = 0.0f;
    float y = 0.0f;
};

enum class InputButton : std::uint8_t
{
    Interact = 0,
    Run = 1,
    StorageRetest = 2,
    DebugToggle = 3,
    ModelTestToggle = 4,
    ModelLoadGlb = 5,
    ModelLoadIqm = 6,
    ModelAnimToggle = 7,
    ModelCountDec = 8,
    ModelCountInc = 9,
    Count = 10
};

struct VirtualJoystickState
{
    bool active = false;
    std::int32_t touch_id = -1;
    float origin_x = 0.0f;
    float origin_y = 0.0f;
    float knob_x = 0.0f;
    float knob_y = 0.0f;
    float radius = 96.0f;
};

struct TouchLayout
{
    float screen_w = 1600.0f;
    float screen_h = 720.0f;
    float left_zone_ratio = 0.40f;
    float joystick_radius = 96.0f;
    float joystick_deadzone = 0.12f;
    SafeAreaInsets safe_area{};

    // Touch targets >= 80 px on 1600x720 landscape reference, inset by safe_area.
    Rect interact_button{1368.0f, 484.0f, 136.0f, 104.0f};
    Rect run_button{1208.0f, 560.0f, 136.0f, 96.0f};
    Rect debug_button{1364.0f, 24.0f, 140.0f, 80.0f};
    Rect retest_button{1196.0f, 24.0f, 144.0f, 80.0f};
    Rect model_test_button{1012.0f, 24.0f, 160.0f, 80.0f};

    // Shown only when debug mode AND model test mode are both open.
    Rect model_anim_button{1016.0f, 120.0f, 160.0f, 80.0f};
    Rect model_glb_button{1200.0f, 120.0f, 140.0f, 80.0f};
    Rect model_iqm_button{1364.0f, 120.0f, 140.0f, 80.0f};
    Rect model_dec_button{1200.0f, 216.0f, 140.0f, 80.0f};
    Rect model_inc_button{1364.0f, 216.0f, 140.0f, 80.0f};

    static TouchLayout for_screen(float width,
                                  float height,
                                  const SafeAreaInsets& safe_area = SafeAreaInsets{});
};

struct InputFrame
{
    // Normalized movement vector [-1, 1]; +x is right, +y is forward/up on screen.
    Vec2 move_vec{};
    // Screen-space pixel delta for camera look during this frame.
    Vec2 look_delta{};

    bool buttons_down[static_cast<std::size_t>(InputButton::Count)]{};
    bool buttons_pressed[static_cast<std::size_t>(InputButton::Count)]{};
    bool run_toggled = false;

    VirtualJoystickState joystick{};
    std::int32_t look_touch_id = -1;
    Vec2 look_touch_pos{};
    std::uint32_t interact_press_count = 0;

    std::size_t active_touch_count = 0;
    TouchSample active_touches[kMaxTouchSamples]{};

    bool is_down(InputButton button) const;
    bool just_pressed(InputButton button) const;
};

// Pure raylib-free multi-touch processor tracking pointers by touch ID.
class TouchInputProcessor
{
public:
    void reset();

    InputFrame update(const TouchSample* samples,
                      std::size_t sample_count,
                      const TouchLayout& layout,
                      bool debug_buttons_enabled = true,
                      bool model_test_buttons_enabled = false,
                      const Rect* blocked_rects = nullptr,
                      std::size_t blocked_rect_count = 0);

private:
    static constexpr std::size_t kButtonCount = static_cast<std::size_t>(InputButton::Count);

    bool had_touch_id(std::int32_t id) const;
    const Rect& button_rect(std::size_t index, const TouchLayout& layout) const;

    VirtualJoystickState joystick_{};
    std::int32_t look_touch_id_ = -1;
    Vec2 look_prev_pos_{};
    Vec2 look_pos_{};

    std::int32_t button_touch_ids_[kButtonCount]{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
    bool run_toggled_ = false;
    std::uint32_t interact_press_count_ = 0;

    std::size_t prev_touch_count_ = 0;
    std::int32_t prev_touch_ids_[kMaxTouchSamples]{-1, -1, -1, -1, -1, -1, -1, -1};
};

} // namespace ns::input
