#pragma once

#include <cstddef>
#include <cstdint>

namespace ns::country
{

constexpr int kSupportedSchemaVersion = 1;
constexpr std::size_t kMaxCountries = 8;
constexpr std::size_t kMaxFlagColors = 3;
constexpr std::size_t kMaxNamePoolEntries = 16;
constexpr std::size_t kMaxMinistries = 8;
constexpr std::size_t kMaxTimeSpeeds = 6;
constexpr std::size_t kMaxShortText = 32;
constexpr std::size_t kMaxMediumText = 64;
constexpr std::size_t kMaxLongText = 160;

struct RgbaColor
{
    std::uint8_t r = 255;
    std::uint8_t g = 255;
    std::uint8_t b = 255;
    std::uint8_t a = 255;
};

struct TimeSpeedOption
{
    char id[kMaxShortText]{};
    char label[kMaxShortText]{};
    float multiplier = 1.0f;
};

struct TimeConfig
{
    int schema = 0;
    float real_seconds_per_game_hour = 60.0f;
    int days_per_month = 30;
    int months_per_year = 12;
    char default_speed_id[kMaxShortText]{};
    std::size_t default_speed_index = 0;
    std::size_t speed_count = 0;
    TimeSpeedOption speeds[kMaxTimeSpeeds]{};
};

struct CountryProfile
{
    char id[8]{};
    char name[kMaxMediumText]{};
    char capital[kMaxMediumText]{};
    char government_type[kMaxShortText]{};
    char government_label[kMaxMediumText]{};
    char head_title[kMaxShortText]{};
    char npc_greeting[kMaxLongText]{};
    char currency_code[16]{};
    char difficulty[kMaxShortText]{};

    std::size_t flag_color_count = 0;
    RgbaColor flag_colors[kMaxFlagColors]{};

    std::size_t first_name_count = 0;
    char first_names[kMaxNamePoolEntries][kMaxShortText]{};

    std::size_t last_name_count = 0;
    char last_names[kMaxNamePoolEntries][kMaxShortText]{};
};

struct CountryEconomyStarter
{
    bool is_game_balance_only = false;
    char balance_note[kMaxLongText]{};
    int starting_budget_units = 0;
    int monthly_revenue_units = 0;
    int monthly_expense_units = 0;
    int gdp_index = 0;
    int tax_rate_pct = 0;
    int health_budget_pct = 0;
    int education_budget_pct = 0;
};

struct CountryGovernmentStarter
{
    int approval_initial = 0;
    int stability_initial = 0;
    int parliament_total_seats = 0;
    int governing_coalition_seats = 0;
    std::size_t ministry_count = 0;
    char ministries[kMaxMinistries][kMaxShortText]{};
};

struct CountryTierInfo
{
    char tier[4]{};
    char default_city_id[kMaxShortText]{};
};

struct CountryData
{
    CountryProfile profile{};
    CountryEconomyStarter economy{};
    CountryGovernmentStarter government{};
    CountryTierInfo tier_info{};
};

struct CountryCatalog
{
    TimeConfig time_config{};
    std::size_t country_count = 0;
    CountryData countries[kMaxCountries]{};
};

void generate_president_name(const CountryData& country,
                             std::uint32_t seed,
                             char* out_buf,
                             std::size_t out_cap);

void format_npc_greeting(const CountryData& country,
                         const char* president_name,
                         char* out_buf,
                         std::size_t out_cap);

} // namespace ns::country
