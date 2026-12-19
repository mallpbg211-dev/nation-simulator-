#include "ns/country/country_select_state.hpp"

#include <algorithm>
#include <cstring>

namespace ns::country
{

bool UiRect::contains(float px, float py) const
{
    return w > 0.0f && h > 0.0f && px >= x && px <= (x + w) && py >= y && py <= (y + h);
}

CountrySelectLayout CountrySelectLayout::for_screen(float screen_w,
                                                    float screen_h,
                                                    float safe_left,
                                                    float safe_top,
                                                    float safe_right,
                                                    float safe_bottom,
                                                    std::size_t country_count,
                                                    std::size_t speed_count)
{
    CountrySelectLayout layout;
    layout.screen_w = (screen_w > 1.0f) ? screen_w : 1600.0f;
    layout.screen_h = (screen_h > 1.0f) ? screen_h : 720.0f;

    const float scale_x = layout.screen_w / 1600.0f;
    const float scale_y = layout.screen_h / 720.0f;
    const float scale = std::min(scale_x, scale_y);

    const float left = std::max(0.0f, safe_left);
    const float top = std::max(0.0f, safe_top);
    const float right = std::max(0.0f, safe_right);
    const float bottom = std::max(0.0f, safe_bottom);

    const float usable_w = std::max(320.0f, layout.screen_w - left - right);
    const float usable_h = std::max(240.0f, layout.screen_h - top - bottom);
    const float safe_right_x = left + usable_w;
    const float safe_bottom_y = top + usable_h;

    const float min_btn = 80.0f;
    const float gap = std::max(12.0f, 16.0f * scale);

    // Top-right button on CountrySelect to reach Phase 2 debug/model bench directly.
    const float qdbg_w = std::max(min_btn, 180.0f * scale);
    const float qdbg_h = std::max(min_btn, 80.0f * scale);
    layout.quick_debug_button = UiRect{safe_right_x - qdbg_w, top, qdbg_w, qdbg_h};

    // Country cards row
    const std::size_t visible_cards = std::min<std::size_t>(country_count, 3U);
    layout.card_count = visible_cards;
    const float cards_y = top + std::max(94.0f, 102.0f * scale);
    const float bottom_row_h = std::max(min_btn, 84.0f * scale);
    const float cards_h = std::max(160.0f, usable_h - (cards_y - top) - bottom_row_h - gap * 1.4f);

    if (visible_cards > 0)
    {
        const float total_gaps = gap * static_cast<float>(visible_cards - 1);
        const float card_w = (usable_w - total_gaps) / static_cast<float>(visible_cards);
        for (std::size_t i = 0; i < visible_cards; ++i)
        {
            layout.country_cards[i] = UiRect{
                left + static_cast<float>(i) * (card_w + gap),
                cards_y,
                card_w,
                cards_h
            };
        }
    }

    // Bottom action row on CountrySelect: [Info box] [MUAT SIMPANAN] [ACAK NAMA] [MULAI MEMERINTAH]
    const float action_y = safe_bottom_y - bottom_row_h;
    const float start_w = std::max(min_btn, 266.0f * scale);
    const float reroll_w = std::max(min_btn, 184.0f * scale);
    const float load_w = std::max(min_btn, 210.0f * scale);
    layout.start_button = UiRect{safe_right_x - start_w, action_y, start_w, bottom_row_h};
    layout.reroll_name_button =
        UiRect{layout.start_button.x - gap - reroll_w, action_y, reroll_w, bottom_row_h};
    layout.load_button =
        UiRect{layout.reroll_name_button.x - gap - load_w, action_y, load_w, bottom_row_h};

    // Playing / Debug top-left bar: [JEDA/MENU] + data-driven speed buttons [Jeda, 1x, 2x, 3x]
    const float bar_h = std::max(min_btn, 80.0f * scale);
    const float pause_w = std::max(min_btn, 114.0f * scale);
    layout.pause_menu_button = UiRect{left, top, pause_w, bar_h};

    const std::size_t visible_speeds = std::min(speed_count, kMaxTimeSpeeds);
    layout.speed_button_count = visible_speeds;
    const float spd_w = std::max(min_btn, 80.0f * scale);
    const float spd_gap = std::max(6.0f, 8.0f * scale);
    float cur_x = layout.pause_menu_button.x + layout.pause_menu_button.w + spd_gap;
    for (std::size_t i = 0; i < visible_speeds; ++i)
    {
        layout.speed_buttons[i] = UiRect{cur_x, top, spd_w, bar_h};
        cur_x += spd_w + spd_gap;
    }

    return layout;
}

void CountrySessionState::initialize_from_catalog()
{
    active_speed_index = (catalog.time_config.default_speed_index < catalog.time_config.speed_count)
                             ? catalog.time_config.default_speed_index
                             : 0U;
    if (catalog.country_count > 0)
    {
        select_country(0U);
    }
    else
    {
        president_name[0] = '\0';
        npc_greeting[0] = '\0';
    }
}

void CountrySessionState::select_country(std::size_t index)
{
    if (catalog.country_count == 0)
    {
        return;
    }
    selected_country_index = std::min(index, catalog.country_count - 1U);
    const CountryData& c = catalog.countries[selected_country_index];
    generate_president_name(c, name_seed, president_name, sizeof(president_name));
    format_npc_greeting(c, president_name, npc_greeting, sizeof(npc_greeting));
}

bool CountrySessionState::select_country_by_id(const char* country_id)
{
    if (country_id == nullptr)
    {
        return false;
    }
    for (std::size_t i = 0; i < catalog.country_count; ++i)
    {
        if (std::strcmp(catalog.countries[i].profile.id, country_id) == 0)
        {
            select_country(i);
            return true;
        }
    }
    return false;
}

void CountrySessionState::reroll_president_name()
{
    ++name_seed;
    if (catalog.country_count > 0)
    {
        const CountryData& c = catalog.countries[selected_country_index];
        generate_president_name(c, name_seed, president_name, sizeof(president_name));
        format_npc_greeting(c, president_name, npc_greeting, sizeof(npc_greeting));
    }
}

void CountrySessionState::start_game()
{
    if (catalog.country_count > 0)
    {
        screen_mode = GameScreenMode::Playing;
    }
}

void CountrySessionState::enter_debug_arena()
{
    screen_mode = GameScreenMode::DebugArena;
}

void CountrySessionState::return_to_select()
{
    screen_mode = GameScreenMode::CountrySelect;
}

void CountrySessionState::select_speed(std::size_t speed_idx)
{
    if (speed_idx < catalog.time_config.speed_count)
    {
        active_speed_index = speed_idx;
    }
}

const CountryData* CountrySessionState::active_country() const
{
    if (!catalog_loaded || selected_country_index >= catalog.country_count)
    {
        return nullptr;
    }
    return &catalog.countries[selected_country_index];
}

const TimeSpeedOption* CountrySessionState::active_speed() const
{
    if (!catalog_loaded || active_speed_index >= catalog.time_config.speed_count)
    {
        return nullptr;
    }
    return &catalog.time_config.speeds[active_speed_index];
}

CountryUiAction CountrySessionState::handle_tap(float px,
                                                float py,
                                                const CountrySelectLayout& layout)
{
    if (screen_mode == GameScreenMode::CountrySelect)
    {
        if (layout.quick_debug_button.contains(px, py))
        {
            enter_debug_arena();
            return CountryUiAction::QuickDebug;
        }
        if (layout.load_button.contains(px, py))
        {
            return CountryUiAction::LoadGame;
        }
        for (std::size_t i = 0; i < layout.card_count && i < catalog.country_count; ++i)
        {
            if (layout.country_cards[i].contains(px, py))
            {
                select_country(i);
                return CountryUiAction::SelectCountry;
            }
        }
        if (layout.reroll_name_button.contains(px, py))
        {
            reroll_president_name();
            return CountryUiAction::RerollName;
        }
        if (layout.start_button.contains(px, py) && catalog.country_count > 0)
        {
            start_game();
            return CountryUiAction::StartGame;
        }
        return CountryUiAction::None;
    }

    if (layout.pause_menu_button.contains(px, py))
    {
        if (screen_mode == GameScreenMode::DebugArena)
        {
            return_to_select();
            return CountryUiAction::ReturnToCountrySelect;
        }
        return CountryUiAction::OpenPauseMenu;
    }

    if (screen_mode == GameScreenMode::Playing)
    {
        for (std::size_t i = 0; i < layout.speed_button_count; ++i)
        {
            if (layout.speed_buttons[i].contains(px, py))
            {
                select_speed(i);
                return CountryUiAction::SelectSpeed;
            }
        }
    }
    return CountryUiAction::None;
}

} // namespace ns::country
