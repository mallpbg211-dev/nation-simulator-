#pragma once

#include "ns/input/input_frame.hpp"

namespace ns::input
{

// Polls raylib touch points (with desktop mouse fallback ONLY when GetTouchPointCount() == 0)
// and translates them into a platform-independent InputFrame.
class RaylibInputAdapter
{
public:
    InputFrame poll(bool window_focused, float screen_width, float screen_height);
    const TouchLayout& layout() const;

private:
    TouchInputProcessor processor_{};
    TouchLayout layout_{};
};

} // namespace ns::input
