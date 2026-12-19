#pragma once

#include "ns/country/country_types.hpp"

#include <cstddef>
#include <cstdint>

namespace ns::country
{

enum class GameScreenMode : std::uint8_t
{
    CountrySelect = 0,
    Playing = 1,
    DebugArena = 2
};

struct UiRect
{
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;

    bool contains(float px, float py) const;
};

struct CountrySelectLayout
{
    float screen_w = 1600.0f;
    float screen_h = 720.0f;

    // CountrySelect screen rects
    std::size_t card_count = 0;
    UiRect country_cards[kMaxCountries]{};
    UiRect load_button{};
    UiRect reroll_name_button{};
    UiRect start_button{};
    UiRect quick_debug_button{};

    // Playing top-bar rects (pause menu button + data-driven speed buttons + debug toggle)
    UiRect pause_menu_button{};
    std::size_t speed_button_count = 0;
    UiRect speed_buttons[kMaxTimeSpeeds]{};

    static CountrySelectLayout for_screen(float screen_w,
                                          float screen_h,
                                          float safe_left,
                                          float safe_top,
                                          float safe_right,
                                          float safe_bottom,
                                          std::size_t country_count,
                                          std::size_t speed_count);
};

enum class CountryUiAction : std::uint8_t
{
    None = 0,
    SelectCountry = 1,
    RerollName = 2,
    StartGame = 3,
    QuickDebug = 4,
    ReturnToCountrySelect = 5,
    SelectSpeed = 6,
    LoadGame = 7,
    OpenPauseMenu = 8
};

struct CountrySessionState
{
    bool catalog_loaded = false;
    char load_error[256]{};
    CountryCatalog catalog{};

    GameScreenMode screen_mode = GameScreenMode::CountrySelect;
    std::size_t selected_country_index = 0;
    std::uint32_t name_seed = 1U;
    char president_name[kMaxMediumText]{};
    char npc_greeting[kMaxLongText]{};
    std::size_t active_speed_index = 0;

    void initialize_from_catalog();
    void select_country(std::size_t index);
    bool select_country_by_id(const char* country_id);
    void reroll_president_name();
    void start_game();
    void enter_debug_arena();
    void return_to_select();
    void select_speed(std::size_t speed_idx);

    const CountryData* active_country() const;
    const TimeSpeedOption* active_speed() const;

    CountryUiAction handle_tap(float px, float py, const CountrySelectLayout& layout);
};

} // namespace ns::country
