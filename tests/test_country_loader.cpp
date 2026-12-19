#include "ns/country/country_loader.hpp"
#include "ns/country/country_select_state.hpp"

#include <cstdio>
#include <cstring>

#ifndef NS_TEST_DATA_DIR
#define NS_TEST_DATA_DIR "assets/data"
#endif

namespace
{

int g_failures = 0;

void check(bool condition, const char* name)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", name);
        ++g_failures;
    }
}

bool host_test_read_fn(const char* relative_path,
                       char* out_buf,
                       std::size_t out_cap,
                       std::size_t& out_len,
                       void* user_ctx)
{
    const char* root = static_cast<const char*>(user_ctx);
    return ns::country::posix_read_asset(root, relative_path, out_buf, out_cap, out_len);
}

void test_valid_real_assets_catalog()
{
    ns::country::CountryCatalog catalog{};
    const ns::country::ValidationResult res = ns::country::load_country_catalog(
        host_test_read_fn, const_cast<char*>(NS_TEST_DATA_DIR), catalog);
    if (!res.ok)
    {
        std::fprintf(stderr, "Catalog load error: %s\n", res.error);
    }
    check(res.ok, "valid assets/data catalog loads and validates cleanly");
    check(catalog.country_count == 3U, "catalog loads 3 countries (IDN, NUS, VAL)");

    // Check data-driven time speeds (pause, 1x, 2x, 3x)
    check(catalog.time_config.schema == 1, "time_config schema is 1");
    check(catalog.time_config.speed_count == 4U, "time_config loads 4 speed options");
    check(std::strcmp(catalog.time_config.speeds[0].label, "Jeda") == 0 &&
              catalog.time_config.speeds[0].multiplier == 0.0f,
          "speed 0 is Jeda (0x)");
    check(std::strcmp(catalog.time_config.speeds[1].label, "1x") == 0 &&
              catalog.time_config.speeds[1].multiplier == 1.0f,
          "speed 1 is 1x");
    check(std::strcmp(catalog.time_config.speeds[2].label, "2x") == 0 &&
              catalog.time_config.speeds[2].multiplier == 2.0f,
          "speed 2 is 2x");
    check(std::strcmp(catalog.time_config.speeds[3].label, "3x") == 0 &&
              catalog.time_config.speeds[3].multiplier == 3.0f,
          "speed 3 is 3x");
    check(catalog.time_config.default_speed_index == 1U, "default speed is normal (1x)");

    // Verify all 3 countries
    check(std::strcmp(catalog.countries[0].profile.id, "IDN") == 0, "first country is IDN");
    check(std::strcmp(catalog.countries[1].profile.id, "NUS") == 0, "second country is NUS");
    check(std::strcmp(catalog.countries[2].profile.id, "VAL") == 0, "third country is VAL");
    for (std::size_t i = 0; i < catalog.country_count; ++i)
    {
        const ns::country::CountryData& c = catalog.countries[i];
        check(c.economy.is_game_balance_only, "country marked is_game_balance_only=true");
        check(c.profile.first_name_count > 0U && c.profile.last_name_count > 0U,
              "country has non-empty president name pool");
        check(c.government.ministry_count == 3U, "country has 3 ministries");

        char name_buf[64]{};
        ns::country::generate_president_name(c, 42U, name_buf, sizeof(name_buf));
        check(name_buf[0] != '\0' && std::strchr(name_buf, ' ') != nullptr,
              "generated president name has first + last name");

        char greet_buf[160]{};
        ns::country::format_npc_greeting(c, name_buf, greet_buf, sizeof(greet_buf));
        check(std::strstr(greet_buf, name_buf) != nullptr,
              "formatted NPC greeting inserts generated president name");
    }
}

void test_validator_rejects_wrong_schema_and_missing_fields()
{
    // 1. Wrong schema version in time_config.json
    const char* bad_schema_time =
        R"({"schema":2,"real_seconds_per_game_hour":60,"days_per_month":30,"months_per_year":12,"default_speed_id":"normal","speeds":[{"id":"normal","label":"1x","multiplier":1.0}]})";
    ns::country::TimeConfig tc{};
    ns::country::ValidationResult r1 = ns::country::parse_and_validate_time_config(
        bad_schema_time, std::strlen(bad_schema_time), tc);
    check(!r1.ok && r1.error[0] != '\0', "rejects wrong schema version in time_config.json");

    // 2. Missing speeds field in time_config.json
    const char* missing_speeds_time =
        R"({"schema":1,"real_seconds_per_game_hour":60,"days_per_month":30,"months_per_year":12,"default_speed_id":"normal"})";
    ns::country::ValidationResult r2 = ns::country::parse_and_validate_time_config(
        missing_speeds_time, std::strlen(missing_speeds_time), tc);
    check(!r2.ok && r2.error[0] != '\0', "rejects missing 'speeds' in time_config.json");

    // 3. Wrong schema in countries/index.json
    const char* bad_index = R"({"schema":99,"countries":["IDN"]})";
    char ids[ns::country::kMaxCountries][8]{};
    std::size_t id_count = 0;
    ns::country::ValidationResult r3 =
        ns::country::parse_and_validate_country_index(bad_index, std::strlen(bad_index), ids, id_count);
    check(!r3.ok, "rejects wrong schema version in countries/index.json");

    // Valid baseline buffers for single-field fault injection
    const char* valid_profile =
        R"({"schema":1,"id":"TST","name":"Testia","capital":"Kota Uji","government_type":"presidential_republic","government_label":"Republik","head_title":"Presiden","npc_greeting":"Halo {title} {name}","currency_code":"TST","difficulty":"Sedang","flag_colors":["#112233","#FFFFFF"],"president_first_names":["Adi"],"president_last_names":["Putra"]})";
    const char* valid_econ =
        R"({"schema":1,"is_game_balance_only":true,"balance_note":"Game only","starting_budget_units":1000,"monthly_revenue_units":200,"monthly_expense_units":180,"gdp_index":100,"tax_rate_pct":15,"health_budget_pct":15,"education_budget_pct":15})";
    const char* valid_gov =
        R"({"schema":1,"approval_initial":60,"stability_initial":70,"parliament_total_seats":100,"governing_coalition_seats":55,"ministries":["finance","health","education"]})";
    const char* valid_tier = R"({"schema":1,"tier":"A","default_city_id":"capital"})";

    ns::country::CountryData cd{};
    ns::country::CountryJsonBuffers ok_buf{
        valid_profile, std::strlen(valid_profile),
        valid_econ, std::strlen(valid_econ),
        valid_gov, std::strlen(valid_gov),
        valid_tier, std::strlen(valid_tier),
    };
    check(ns::country::parse_and_validate_country_bundle("TST", ok_buf, cd).ok,
          "valid baseline country bundle passes");

    // 4. Missing head_title in profile.json
    const char* missing_title_profile =
        R"({"schema":1,"id":"TST","name":"Testia","capital":"Kota Uji","government_type":"presidential_republic","government_label":"Republik","npc_greeting":"Halo {name}","currency_code":"TST","difficulty":"Sedang","flag_colors":["#112233"],"president_first_names":["Adi"],"president_last_names":["Putra"]})";
    ns::country::CountryJsonBuffers b_missing_title = ok_buf;
    b_missing_title.profile_json = missing_title_profile;
    b_missing_title.profile_len = std::strlen(missing_title_profile);
    check(!ns::country::parse_and_validate_country_bundle("TST", b_missing_title, cd).ok,
          "rejects profile.json missing head_title");

    // 5. Wrong schema in economy.json
    const char* bad_schema_econ =
        R"({"schema":2,"is_game_balance_only":true,"balance_note":"Game only","starting_budget_units":1000,"monthly_revenue_units":200,"monthly_expense_units":180,"gdp_index":100,"tax_rate_pct":15,"health_budget_pct":15,"education_budget_pct":15})";
    ns::country::CountryJsonBuffers b_bad_schema = ok_buf;
    b_bad_schema.economy_json = bad_schema_econ;
    b_bad_schema.economy_len = std::strlen(bad_schema_econ);
    check(!ns::country::parse_and_validate_country_bundle("TST", b_bad_schema, cd).ok,
          "rejects economy.json with wrong schema version");

    // 6. Out-of-range approval in government.json
    const char* bad_gov_range =
        R"({"schema":1,"approval_initial":140,"stability_initial":70,"parliament_total_seats":100,"governing_coalition_seats":55,"ministries":["finance"]})";
    ns::country::CountryJsonBuffers b_bad_gov = ok_buf;
    b_bad_gov.government_json = bad_gov_range;
    b_bad_gov.government_len = std::strlen(bad_gov_range);
    check(!ns::country::parse_and_validate_country_bundle("TST", b_bad_gov, cd).ok,
          "rejects approval_initial > 100");

    // 7. Invalid JSON syntax
    const char* broken_json = R"({"schema": 1, "tier": )";
    ns::country::CountryJsonBuffers b_broken = ok_buf;
    b_broken.tiers_json = broken_json;
    b_broken.tiers_len = std::strlen(broken_json);
    check(!ns::country::parse_and_validate_country_bundle("TST", b_broken, cd).ok,
          "rejects malformed JSON syntax");
}

void test_country_select_state_and_layout()
{
    ns::country::CountrySessionState session;
    const ns::country::ValidationResult res = ns::country::load_country_catalog(
        host_test_read_fn, const_cast<char*>(NS_TEST_DATA_DIR), session.catalog);
    session.catalog_loaded = res.ok;
    session.initialize_from_catalog();
    check(session.catalog_loaded, "session catalog loaded");
    check(session.screen_mode == ns::country::GameScreenMode::CountrySelect,
          "starts on CountrySelect screen");

    const ns::country::CountrySelectLayout layout = ns::country::CountrySelectLayout::for_screen(
        1600.0f, 720.0f, 24.0f, 24.0f, 96.0f, 64.0f, session.catalog.country_count,
        session.catalog.time_config.speed_count);

    check(layout.card_count == 3U, "layout builds 3 country cards");
    check(layout.start_button.w >= 80.0f && layout.start_button.h >= 80.0f,
          "start button >= 80px");
    check(layout.reroll_name_button.w >= 80.0f && layout.reroll_name_button.h >= 80.0f,
          "reroll button >= 80px");
    check(layout.load_button.w >= 80.0f && layout.load_button.h >= 80.0f,
          "load button >= 80px");
    check(layout.quick_debug_button.w >= 80.0f && layout.quick_debug_button.h >= 80.0f,
          "quick debug button >= 80px");
    check(layout.pause_menu_button.w >= 80.0f && layout.pause_menu_button.h >= 80.0f,
          "pause/menu button >= 80px");
    for (std::size_t i = 0; i < layout.speed_button_count; ++i)
    {
        check(layout.speed_buttons[i].w >= 80.0f && layout.speed_buttons[i].h >= 80.0f,
              "speed button >= 80px");
    }

    // Tap 2nd country card (NUS)
    const ns::country::CountryUiAction act_card = session.handle_tap(
        layout.country_cards[1].x + 20.0f, layout.country_cards[1].y + 20.0f, layout);
    check(act_card == ns::country::CountryUiAction::SelectCountry, "tapping card selects country");
    check(session.selected_country_index == 1U, "selected index becomes 1 (NUS)");

    // Tap MUAT SIMPANAN -> emits LoadGame action
    const ns::country::CountryUiAction act_load = session.handle_tap(
        layout.load_button.x + 10.0f, layout.load_button.y + 10.0f, layout);
    check(act_load == ns::country::CountryUiAction::LoadGame,
          "tapping MUAT SIMPANAN returns LoadGame");

    // Tap ACAK NAMA -> seed advances and name changes
    char prev_name[64]{};
    std::snprintf(prev_name, sizeof(prev_name), "%s", session.president_name);
    const ns::country::CountryUiAction act_reroll = session.handle_tap(
        layout.reroll_name_button.x + 10.0f, layout.reroll_name_button.y + 10.0f, layout);
    check(act_reroll == ns::country::CountryUiAction::RerollName, "tapping ACAK NAMA rerolls");
    check(session.name_seed == 2U, "name seed incremented");
    check(std::strcmp(prev_name, session.president_name) != 0,
          "reroll generates a new president name from pool");

    // Tap MULAI MEMERINTAH -> transitions to Playing
    const ns::country::CountryUiAction act_start = session.handle_tap(
        layout.start_button.x + 10.0f, layout.start_button.y + 10.0f, layout);
    check(act_start == ns::country::CountryUiAction::StartGame, "tapping start enters Playing");
    check(session.screen_mode == ns::country::GameScreenMode::Playing, "screen is Playing");

    // Tap 3x speed button (index 3)
    const ns::country::CountryUiAction act_spd = session.handle_tap(
        layout.speed_buttons[3].x + 10.0f, layout.speed_buttons[3].y + 10.0f, layout);
    check(act_spd == ns::country::CountryUiAction::SelectSpeed, "tapping speed selects speed");
    check(session.active_speed_index == 3U && session.active_speed()->multiplier == 3.0f,
          "selected speed is 3x");

    // Tap MENU button in Playing -> opens pause menu
    const ns::country::CountryUiAction act_pause = session.handle_tap(
        layout.pause_menu_button.x + 10.0f,
        layout.pause_menu_button.y + 10.0f,
        layout);
    check(act_pause == ns::country::CountryUiAction::OpenPauseMenu,
          "tapping MENU in Playing returns OpenPauseMenu");

    // Return to select, enter DebugArena, and verify top-left button returns to CountrySelect
    session.return_to_select();
    const ns::country::CountryUiAction act_dbg = session.handle_tap(
        layout.quick_debug_button.x + 10.0f, layout.quick_debug_button.y + 10.0f, layout);
    check(act_dbg == ns::country::CountryUiAction::QuickDebug &&
              session.screen_mode == ns::country::GameScreenMode::DebugArena,
          "tapping Mode Debug enters DebugArena");

    const ns::country::CountryUiAction act_back = session.handle_tap(
        layout.pause_menu_button.x + 10.0f,
        layout.pause_menu_button.y + 10.0f,
        layout);
    check(act_back == ns::country::CountryUiAction::ReturnToCountrySelect,
          "tapping top-left button in DebugArena returns to CountrySelect");
    check(session.screen_mode == ns::country::GameScreenMode::CountrySelect,
          "screen is back to CountrySelect");
}

} // namespace

int main()
{
    test_valid_real_assets_catalog();
    test_validator_rejects_wrong_schema_and_missing_fields();
    test_country_select_state_and_layout();

    if (g_failures != 0)
    {
        std::fprintf(stderr, "Country loader tests failed: %d failure(s)\n", g_failures);
        return 1;
    }

    std::printf("All Langkah 1 country loader & validator host tests passed.\n");
    return 0;
}
