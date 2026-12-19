#include "ns/input/raylib_input_adapter.hpp"

#include <raylib.h>

#include <cstddef>

namespace ns::input
{

void RaylibInputAdapter::set_safe_area(const SafeAreaInsets& insets)
{
    safe_area_ = insets;
}

const SafeAreaInsets& RaylibInputAdapter::safe_area() const
{
    return safe_area_;
}

InputFrame RaylibInputAdapter::poll(bool window_focused,
                                    float screen_width,
                                    float screen_height,
                                    bool debug_buttons_enabled,
                                    bool model_test_buttons_enabled,
                                    const Rect* blocked_rects,
                                    std::size_t blocked_rect_count)
{
    layout_ = TouchLayout::for_screen(screen_width, screen_height, safe_area_);

    if (!window_focused)
    {
        processor_.reset();
        return processor_.update(nullptr,
                                 0,
                                 layout_,
                                 debug_buttons_enabled,
                                 model_test_buttons_enabled,
                                 blocked_rects,
                                 blocked_rect_count);
    }

    TouchSample samples[kMaxTouchSamples]{};
    std::size_t count = 0;

    const int raw_touch_count = GetTouchPointCount();
    if (raw_touch_count > 0)
    {
        for (int i = 0; i < raw_touch_count && count < kMaxTouchSamples; ++i)
        {
            const Vector2 pos = GetTouchPosition(i);
            const int id = GetTouchPointId(i);
            if (id >= 0)
            {
                samples[count] = TouchSample{static_cast<std::int32_t>(id), pos.x, pos.y};
                ++count;
            }
        }
    }
    else if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        // Mouse fallback is strictly gated on GetTouchPointCount() == 0 so Android's
        // touch-to-mouse emulation never double-counts active touch points.
        const Vector2 mouse_pos = GetMousePosition();
        samples[0] = TouchSample{0, mouse_pos.x, mouse_pos.y};
        count = 1;
    }

    return processor_.update(samples,
                             count,
                             layout_,
                             debug_buttons_enabled,
                             model_test_buttons_enabled,
                             blocked_rects,
                             blocked_rect_count);
}

const TouchLayout& RaylibInputAdapter::layout() const
{
    return layout_;
}

} // namespace ns::input
