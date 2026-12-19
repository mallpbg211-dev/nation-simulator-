#include "ns/core/app_state.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace ns::core
{

namespace
{

constexpr const char* kPayloadPrefix = "NSIM_P1_RW|";

float wrap_degrees(float deg)
{
    float wrapped = std::fmod(deg, 360.0f);
    if (wrapped < 0.0f)
    {
        wrapped += 360.0f;
    }
    return wrapped;
}

} // namespace

void step_phase1_state(Phase1AppState& state, float raw_dt_sec)
{
    if (raw_dt_sec < 0.0f)
    {
        raw_dt_sec = 0.0f;
    }
    else if (raw_dt_sec > kMaxFrameDeltaSec)
    {
        raw_dt_sec = kMaxFrameDeltaSec;
    }

    state.last_dt_sec = raw_dt_sec;

    if (state.paused)
    {
        return;
    }

    state.elapsed_active_sec += raw_dt_sec;
    state.cube_yaw_deg = wrap_degrees(state.cube_yaw_deg + kCubeYawSpeedDegPerSec * raw_dt_sec);
    state.cube_pitch_deg =
        wrap_degrees(state.cube_pitch_deg + kCubePitchSpeedDegPerSec * raw_dt_sec);
}

bool set_phase1_focus(Phase1AppState& state, bool focused)
{
    const bool next_paused = !focused;
    if (state.paused == next_paused)
    {
        return false;
    }

    state.paused = next_paused;
    if (state.paused)
    {
        ++state.pause_count;
    }
    else
    {
        ++state.resume_count;
    }
    return true;
}

bool format_storage_payload(std::uint32_t counter, char* out_buf, std::size_t out_capacity)
{
    if (out_buf == nullptr || out_capacity < kStoragePayloadCapacity)
    {
        return false;
    }

    const int written =
        std::snprintf(out_buf, out_capacity, "%s%u", kPayloadPrefix, static_cast<unsigned>(counter));
    return written > 0 && static_cast<std::size_t>(written) < out_capacity;
}

bool parse_storage_payload(const char* text, std::uint32_t& out_counter)
{
    if (text == nullptr)
    {
        return false;
    }

    const std::size_t prefix_len = std::strlen(kPayloadPrefix);
    if (std::strncmp(text, kPayloadPrefix, prefix_len) != 0)
    {
        return false;
    }

    const char* digits = text + prefix_len;
    if (*digits == '\0')
    {
        return false;
    }

    std::uint32_t parsed = 0;
    for (std::size_t i = 0; digits[i] != '\0'; ++i)
    {
        const char ch = digits[i];
        if (ch == '\n' || ch == '\r')
        {
            if (i == 0)
            {
                return false;
            }
            break;
        }
        if (ch < '0' || ch > '9')
        {
            return false;
        }
        const std::uint32_t digit = static_cast<std::uint32_t>(ch - '0');
        if (parsed > (UINT32_MAX - digit) / 10U)
        {
            return false;
        }
        parsed = parsed * 10U + digit;
    }

    out_counter = parsed;
    return true;
}

} // namespace ns::core
