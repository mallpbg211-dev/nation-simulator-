#pragma once

#include "ns/input/input_frame.hpp"

namespace ns::input
{

// Polls raylib touch points (with desktop mouse fallback ONLY when GetTouchPointCount() == 0)
// and translates them into a platform-independent InputFrame.
class RaylibInputAdapter
{
public:
    void set_safe_area(const SafeAreaInsets& insets);
    const SafeAreaInsets& safe_area() const;

    InputFrame poll(bool window_focused,
                    float screen_width,
                    float screen_height,
                    bool debug_buttons_enabled = true,
                    bool model_test_buttons_enabled = false,
                    const Rect* blocked_rects = nullptr,
                    std::size_t blocked_rect_count = 0);
    const TouchLayout& layout() const;

private:
    TouchInputProcessor processor_{};
    SafeAreaInsets safe_area_{};
    TouchLayout layout_{};
};

} // namespace ns::input
