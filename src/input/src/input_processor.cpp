#include "ns/input/input_frame.hpp"

#include <algorithm>
#include <cmath>

namespace ns::input
{

namespace
{

constexpr float kMinButtonSizePx = 80.0f;
constexpr float kButtonGapPx = 24.0f;

float clamp_float(float v, float lo, float hi)
{
    if (v < lo)
    {
        return lo;
    }
    if (v > hi)
    {
        return hi;
    }
    return v;
}

const TouchSample* find_sample_by_id(const TouchSample* samples,
                                     std::size_t count,
                                     std::int32_t id)
{
    if (id < 0)
    {
        return nullptr;
    }
    for (std::size_t i = 0; i < count; ++i)
    {
        if (samples[i].id == id)
        {
            return &samples[i];
        }
    }
    return nullptr;
}

} // namespace

bool Rect::contains(float px, float py) const
{
    return px >= x && px <= (x + w) && py >= y && py <= (y + h);
}

TouchLayout TouchLayout::for_screen(float width,
                                  float height,
                                  const SafeAreaInsets& safe_area_in)
{
    TouchLayout layout;
    layout.screen_w = width > 1.0f ? width : 1600.0f;
    layout.screen_h = height > 1.0f ? height : 720.0f;

    const float scale_x = layout.screen_w / 1600.0f;
    const float scale_y = layout.screen_h / 720.0f;
    const float scale = std::min(scale_x, scale_y);

    SafeAreaInsets scaled_safe;
    scaled_safe.left = std::max(0.0f, safe_area_in.left * scale);
    scaled_safe.top = std::max(0.0f, safe_area_in.top * scale);
    scaled_safe.right = std::max(0.0f, safe_area_in.right * scale);
    scaled_safe.bottom = std::max(0.0f, safe_area_in.bottom * scale);
    layout.safe_area = scaled_safe;

    layout.joystick_radius = std::max(72.0f, 96.0f * scale);

    const float interact_w = std::max(kMinButtonSizePx, 136.0f * scale);
    const float interact_h = std::max(kMinButtonSizePx, 104.0f * scale);
    const float run_w = std::max(kMinButtonSizePx, 136.0f * scale);
    const float run_h = std::max(kMinButtonSizePx, 96.0f * scale);
    const float debug_w = std::max(kMinButtonSizePx, 140.0f * scale);
    const float debug_h = std::max(kMinButtonSizePx, 80.0f * scale);
    const float retest_w = std::max(kMinButtonSizePx, 144.0f * scale);
    const float retest_h = std::max(kMinButtonSizePx, 80.0f * scale);
    const float model_toggle_w = std::max(kMinButtonSizePx, 160.0f * scale);
    const float model_toggle_h = std::max(kMinButtonSizePx, 80.0f * scale);
    const float model_btn_w = std::max(kMinButtonSizePx, 140.0f * scale);
    const float model_btn_h = std::max(kMinButtonSizePx, 80.0f * scale);
    const float model_anim_w = std::max(kMinButtonSizePx, 160.0f * scale);

    const float gap = std::max(16.0f, kButtonGapPx * scale);
    const float safe_right_x = layout.screen_w - scaled_safe.right;
    const float safe_bottom_y = layout.screen_h - scaled_safe.bottom;

    // Shifted inward left and upward from screen edges to stay clear of Android nav bars.
    layout.interact_button = Rect{
        safe_right_x - interact_w,
        safe_bottom_y - interact_h - run_h * 0.45f - gap,
        interact_w,
        interact_h
    };
    layout.run_button = Rect{
        layout.interact_button.x - gap - run_w,
        safe_bottom_y - run_h,
        run_w,
        run_h
    };
    layout.debug_button = Rect{
        safe_right_x - debug_w,
        scaled_safe.top,
        debug_w,
        debug_h
    };
    layout.retest_button = Rect{
        layout.debug_button.x - gap - retest_w,
        scaled_safe.top,
        retest_w,
        retest_h
    };
    layout.model_test_button = Rect{
        layout.retest_button.x - gap - model_toggle_w,
        scaled_safe.top,
        model_toggle_w,
        model_toggle_h
    };

    const float row2_y = scaled_safe.top + debug_h + gap * 0.75f;
    layout.model_iqm_button = Rect{
        safe_right_x - model_btn_w,
        row2_y,
        model_btn_w,
        model_btn_h
    };
    layout.model_glb_button = Rect{
        layout.model_iqm_button.x - gap - model_btn_w,
        row2_y,
        model_btn_w,
        model_btn_h
    };
    layout.model_anim_button = Rect{
        layout.model_glb_button.x - gap - model_anim_w,
        row2_y,
        model_anim_w,
        model_btn_h
    };

    const float row3_y = row2_y + model_btn_h + gap * 0.75f;
    layout.model_inc_button = Rect{
        safe_right_x - model_btn_w,
        row3_y,
        model_btn_w,
        model_btn_h
    };
    layout.model_dec_button = Rect{
        layout.model_inc_button.x - gap - model_btn_w,
        row3_y,
        model_btn_w,
        model_btn_h
    };

    return layout;
}

bool InputFrame::is_down(InputButton button) const
{
    const std::size_t idx = static_cast<std::size_t>(button);
    if (idx >= static_cast<std::size_t>(InputButton::Count))
    {
        return false;
    }
    return buttons_down[idx];
}

bool InputFrame::just_pressed(InputButton button) const
{
    const std::size_t idx = static_cast<std::size_t>(button);
    if (idx >= static_cast<std::size_t>(InputButton::Count))
    {
        return false;
    }
    return buttons_pressed[idx];
}

void TouchInputProcessor::reset()
{
    joystick_ = VirtualJoystickState{};
    look_touch_id_ = -1;
    look_prev_pos_ = Vec2{};
    look_pos_ = Vec2{};
    for (std::size_t i = 0; i < kButtonCount; ++i)
    {
        button_touch_ids_[i] = -1;
    }
    prev_touch_count_ = 0;
    for (std::size_t i = 0; i < kMaxTouchSamples; ++i)
    {
        prev_touch_ids_[i] = -1;
    }
}

bool TouchInputProcessor::had_touch_id(std::int32_t id) const
{
    for (std::size_t i = 0; i < prev_touch_count_; ++i)
    {
        if (prev_touch_ids_[i] == id)
        {
            return true;
        }
    }
    return false;
}

const Rect& TouchInputProcessor::button_rect(std::size_t index, const TouchLayout& layout) const
{
    switch (static_cast<InputButton>(index))
    {
        case InputButton::Interact:
            return layout.interact_button;
        case InputButton::Run:
            return layout.run_button;
        case InputButton::StorageRetest:
            return layout.retest_button;
        case InputButton::DebugToggle:
            return layout.debug_button;
        case InputButton::ModelTestToggle:
            return layout.model_test_button;
        case InputButton::ModelLoadGlb:
            return layout.model_glb_button;
        case InputButton::ModelLoadIqm:
            return layout.model_iqm_button;
        case InputButton::ModelAnimToggle:
            return layout.model_anim_button;
        case InputButton::ModelCountDec:
            return layout.model_dec_button;
        case InputButton::ModelCountInc:
            return layout.model_inc_button;
        case InputButton::Count:
            break;
    }
    return layout.interact_button;
}

InputFrame TouchInputProcessor::update(const TouchSample* samples,
                                       std::size_t sample_count,
                                       const TouchLayout& layout,
                                       bool debug_buttons_enabled,
                                       bool model_test_buttons_enabled,
                                       const Rect* blocked_rects,
                                       std::size_t blocked_rect_count)
{
    InputFrame frame;

    TouchSample valid_samples[kMaxTouchSamples]{};
    std::size_t valid_count = 0;
    if (samples != nullptr)
    {
        for (std::size_t i = 0; i < sample_count && valid_count < kMaxTouchSamples; ++i)
        {
            if (samples[i].id >= 0)
            {
                valid_samples[valid_count] = samples[i];
                frame.active_touches[valid_count] = samples[i];
                ++valid_count;
            }
        }
    }
    frame.active_touch_count = valid_count;

    // 1. Release bindings whose touch ID is no longer active.
    if (joystick_.active &&
        find_sample_by_id(valid_samples, valid_count, joystick_.touch_id) == nullptr)
    {
        joystick_ = VirtualJoystickState{};
    }

    if (look_touch_id_ >= 0 &&
        find_sample_by_id(valid_samples, valid_count, look_touch_id_) == nullptr)
    {
        look_touch_id_ = -1;
        look_prev_pos_ = Vec2{};
        look_pos_ = Vec2{};
    }

    for (std::size_t b = 0; b < kButtonCount; ++b)
    {
        if (button_touch_ids_[b] >= 0 &&
            find_sample_by_id(valid_samples, valid_count, button_touch_ids_[b]) == nullptr)
        {
            button_touch_ids_[b] = -1;
        }
    }

    // 2. Bind newly pressed touch IDs (hit-test buttons before camera look).
    const float left_split_x = layout.screen_w * layout.left_zone_ratio;
    joystick_.radius = layout.joystick_radius;

    for (std::size_t i = 0; i < valid_count; ++i)
    {
        const TouchSample& sample = valid_samples[i];
        if (had_touch_id(sample.id))
        {
            continue;
        }

        bool consumed = false;
        for (std::size_t b = 0; b < kButtonCount; ++b)
        {
            const InputButton btn = static_cast<InputButton>(b);
            if ((btn == InputButton::StorageRetest || btn == InputButton::ModelTestToggle) &&
                !debug_buttons_enabled)
            {
                continue;
            }
            if ((btn == InputButton::ModelLoadGlb || btn == InputButton::ModelLoadIqm ||
                 btn == InputButton::ModelAnimToggle || btn == InputButton::ModelCountDec ||
                 btn == InputButton::ModelCountInc) &&
                !(debug_buttons_enabled && model_test_buttons_enabled))
            {
                continue;
            }
            if (button_touch_ids_[b] < 0 && button_rect(b, layout).contains(sample.x, sample.y))
            {
                button_touch_ids_[b] = sample.id;
                frame.buttons_pressed[b] = true;
                if (b == static_cast<std::size_t>(InputButton::Interact))
                {
                    ++interact_press_count_;
                }
                else if (b == static_cast<std::size_t>(InputButton::Run))
                {
                    run_toggled_ = !run_toggled_;
                }
                consumed = true;
                break;
            }
        }

        if (consumed)
        {
            continue;
        }

        if (blocked_rects != nullptr)
        {
            for (std::size_t r = 0; r < blocked_rect_count; ++r)
            {
                if (blocked_rects[r].contains(sample.x, sample.y))
                {
                    consumed = true;
                    break;
                }
            }
        }
        if (consumed)
        {
            continue;
        }

        if (sample.x < left_split_x)
        {
            if (!joystick_.active)
            {
                const float r = layout.joystick_radius;
                const float min_x = std::min(layout.safe_area.left + r, left_split_x * 0.5f);
                const float max_x = std::max(min_x, left_split_x - r * 0.25f);
                const float min_y = std::min(layout.safe_area.top + r, layout.screen_h * 0.5f);
                const float max_y = std::max(min_y, layout.screen_h - layout.safe_area.bottom - r);

                joystick_.active = true;
                joystick_.touch_id = sample.id;
                joystick_.origin_x = clamp_float(sample.x, min_x, max_x);
                joystick_.origin_y = clamp_float(sample.y, min_y, max_y);
                joystick_.knob_x = joystick_.origin_x;
                joystick_.knob_y = joystick_.origin_y;
            }
        }
        else
        {
            if (look_touch_id_ < 0)
            {
                look_touch_id_ = sample.id;
                look_prev_pos_ = Vec2{sample.x, sample.y};
                look_pos_ = Vec2{sample.x, sample.y};
            }
        }
    }

    // 3. Evaluate active bindings by touch ID.
    if (joystick_.active)
    {
        if (const TouchSample* joy_sample =
                find_sample_by_id(valid_samples, valid_count, joystick_.touch_id))
        {
            const float dx = joy_sample->x - joystick_.origin_x;
            const float dy = joy_sample->y - joystick_.origin_y;
            const float dist = std::sqrt(dx * dx + dy * dy);
            const float r = layout.joystick_radius > 1.0f ? layout.joystick_radius : 1.0f;

            if (dist > r)
            {
                const float inv = r / dist;
                joystick_.knob_x = joystick_.origin_x + dx * inv;
                joystick_.knob_y = joystick_.origin_y + dy * inv;
            }
            else
            {
                joystick_.knob_x = joy_sample->x;
                joystick_.knob_y = joy_sample->y;
            }

            const float norm_mag = std::min(1.0f, dist / r);
            if (norm_mag > layout.joystick_deadzone && dist > 1e-5f)
            {
                const float rescaled =
                    (norm_mag - layout.joystick_deadzone) / (1.0f - layout.joystick_deadzone);
                const float dir_x = dx / dist;
                const float dir_y = dy / dist;
                frame.move_vec.x = dir_x * rescaled;
                frame.move_vec.y = -dir_y * rescaled;
            }
        }
    }

    if (look_touch_id_ >= 0)
    {
        if (const TouchSample* look_sample =
                find_sample_by_id(valid_samples, valid_count, look_touch_id_))
        {
            frame.look_delta.x = look_sample->x - look_prev_pos_.x;
            frame.look_delta.y = look_sample->y - look_prev_pos_.y;
            look_prev_pos_ = Vec2{look_sample->x, look_sample->y};
            look_pos_ = Vec2{look_sample->x, look_sample->y};
        }
    }

    for (std::size_t b = 0; b < kButtonCount; ++b)
    {
        frame.buttons_down[b] = (button_touch_ids_[b] >= 0);
    }
    frame.buttons_down[static_cast<std::size_t>(InputButton::Run)] = run_toggled_;

    frame.run_toggled = run_toggled_;
    frame.joystick = joystick_;
    frame.look_touch_id = look_touch_id_;
    frame.look_touch_pos = look_pos_;
    frame.interact_press_count = interact_press_count_;

    // 4. Snapshot active touch IDs for edge detection on next frame.
    prev_touch_count_ = valid_count;
    for (std::size_t i = 0; i < valid_count; ++i)
    {
        prev_touch_ids_[i] = valid_samples[i].id;
    }
    for (std::size_t i = valid_count; i < kMaxTouchSamples; ++i)
    {
        prev_touch_ids_[i] = -1;
    }

    return frame;
}

} // namespace ns::input
