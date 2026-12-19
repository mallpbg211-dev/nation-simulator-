#include "ns/country/country_loader.hpp"
#include "ns/sim/game_simulation.hpp"
#include "ns/sim/sim_config_loader.hpp"
#include "ns/world/city_loader.hpp"
#include "ns/world/city_world.hpp"

#include <cmath>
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

bool host_read_fn(const char* relative_path,
                  char* out_buf,
                  std::size_t out_cap,
                  std::size_t& out_len,
                  void* user_ctx)
{
    const char* root = static_cast<const char*>(user_ctx);
    return ns::country::posix_read_asset(root, relative_path, out_buf, out_cap, out_len);
}

void test_load_real_cities_and_sim_config()
{
    ns::country::CountryCatalog catalog{};
    const ns::country::ValidationResult cr =
        ns::country::load_country_catalog(host_read_fn, const_cast<char*>(NS_TEST_DATA_DIR), catalog);
    check(cr.ok && catalog.country_count == 3U, "country catalog loads 3 countries");

    ns::sim::SimulationConfig sim_cfg{};
    const ns::country::ValidationResult sr =
        ns::sim::load_sim_config(host_read_fn, const_cast<char*>(NS_TEST_DATA_DIR), sim_cfg);
    if (!sr.ok)
    {
        std::fprintf(stderr, "sim_config error: %s\n", sr.error);
    }
    check(sr.ok && sim_cfg.schema == 1 && sim_cfg.bill_count == 4U,
          "simulation_config.json loads with 4 bills");

    for (std::size_t i = 0; i < catalog.country_count; ++i)
    {
        ns::world::CityMapData city{};
        const ns::country::ValidationResult wr = ns::world::load_city_map(
            host_read_fn,
            const_cast<char*>(NS_TEST_DATA_DIR),
            catalog.countries[i].profile.id,
            catalog.countries[i].tier_info.default_city_id,
            city);
        if (!wr.ok)
        {
            std::fprintf(stderr, "city load error (%s): %s\n", catalog.countries[i].profile.id, wr.error);
        }
        check(wr.ok, "country capital city.json loads and validates");
        check(city.landmark_count == 5U, "city defines 5 landmarks");
        check(city.npc_count == 10U, "city defines <= 10 NPCs (10)");
        check(city.building_count >= 10U, "city defines placeholder blocks");

        for (std::size_t n = 0; n < city.npc_count; ++n)
        {
            const ns::country::RgbaColor& col = city.npcs[n].color;
            check(col.r >= 60U || col.g >= 60U || col.b >= 60U, "NPC color is non-black/bright");
        }
    }
}

void test_city_validator_rejects_invalid_city()
{
    const char* bad_schema = R"({"schema":2,"city_id":"x","city_name":"X","half_extent_m":50,"ground_color":"#4E6A4D","sky_color":"#6BA4D9","fog_color":"#B8CFE0","fog_start":40,"fog_end":100,"player_spawn":{"x":0,"y":0,"z":0,"yaw_deg":0},"roads":[{"x":0,"z":0,"w":8,"d":20,"color":"#464C54"}],"sidewalks":[],"buildings":[],"landmarks":[],"npcs":[]})";
    ns::world::CityMapData city{};
    check(!ns::world::parse_and_validate_city_json(bad_schema, std::strlen(bad_schema), city).ok,
          "rejects wrong city.json schema");

    // Dark NPC (<60 on all RGB channels) must be rejected
    const char* dark_npc = R"({"schema":1,"city_id":"x","city_name":"X","half_extent_m":50,"ground_color":"#4E6A4D","sky_color":"#6BA4D9","fog_color":"#B8CFE0","fog_start":40,"fog_end":100,"player_spawn":{"x":0,"y":0,"z":0,"yaw_deg":0},"roads":[{"x":0,"z":0,"w":8,"d":20,"color":"#464C54"}],"sidewalks":[],"buildings":[],"landmarks":[
      {"id":"p","kind":"palace","label":"Istana","short_tag":"IST","x":0,"z":-30,"w":10,"h":8,"d":10,"interact_x":0,"interact_z":-22,"interact_radius":6,"color":"#D8AF47"},
      {"id":"d","kind":"parliament","label":"Parlemen","short_tag":"DPR","x":0,"z":30,"w":10,"h":8,"d":10,"interact_x":0,"interact_z":22,"interact_radius":6,"color":"#C95B48"},
      {"id":"f","kind":"finance","label":"Keuangan","short_tag":"KEU","x":25,"z":0,"w":10,"h":8,"d":10,"interact_x":17,"interact_z":0,"interact_radius":6,"color":"#3C9D6B"},
      {"id":"h","kind":"health","label":"Kesehatan","short_tag":"KES","x":-25,"z":-10,"w":10,"h":8,"d":10,"interact_x":-17,"interact_z":-10,"interact_radius":6,"color":"#3D94B8"},
      {"id":"e","kind":"education","label":"Pendidikan","short_tag":"PDD","x":-25,"z":15,"w":10,"h":8,"d":10,"interact_x":-17,"interact_z":15,"interact_radius":6,"color":"#7C62BD"}
    ],"npcs":[{"name":"Gelap","role":"citizen","ax":0,"az":0,"bx":5,"bz":0,"speed":1.2,"color":"#101010"}]})";
    check(!ns::world::parse_and_validate_city_json(dark_npc, std::strlen(dark_npc), city).ok,
          "rejects dark/black NPC color");
}

void test_city_world_collision_landmarks_and_npcs()
{
    ns::world::CityMapData city{};
    const ns::country::ValidationResult wr = ns::world::load_city_map(
        host_read_fn, const_cast<char*>(NS_TEST_DATA_DIR), "IDN", "capital", city);
    check(wr.ok, "IDN capital loads for world test");

    ns::world::CityWorld world;
    world.reset(city);

    // Spawn should be walkable & near Palace
    const int near_palace = world.find_nearby_landmark(city.player_spawn);
    check(near_palace >= 0 && city.landmarks[near_palace].kind == ns::world::LandmarkKind::Palace,
          "player spawn is near Palace interact point");

    // Collision pushes capsule out of landmark center AABB
    const ns::world::LandmarkDef& fin = city.landmarks[2];
    ns::core::Vec3 inside{fin.x, 0.0f, fin.z};
    world.resolve_player_collision(inside, 0.45f);
    const bool pushed_out =
        (std::fabs(inside.x - fin.x) >= fin.w * 0.5f + 0.40f) ||
        (std::fabs(inside.z - fin.z) >= fin.d * 0.5f + 0.40f);
    check(pushed_out, "resolve_player_collision pushes capsule out of landmark footprint");

    // Walking to Finance interact marker detects FinanceMinistry
    const ns::core::Vec3 at_fin{fin.interact_x, 0.0f, fin.interact_z};
    const int near_fin = world.find_nearby_landmark(at_fin);
    check(near_fin == 2 && city.landmarks[near_fin].kind == ns::world::LandmarkKind::FinanceMinistry,
          "find_nearby_landmark detects FinanceMinistry at its interact point");

    // Step NPCs for 2 seconds -> NPC positions advance smoothly within bounds
    const ns::core::Vec3 npc0_start = world.npc_states()[0].pos;
    for (int f = 0; f < 60; ++f)
    {
        world.step_npcs(1.0f / 30.0f);
    }
    const ns::core::Vec3 npc0_end = world.npc_states()[0].pos;
    const float moved_sq = (npc0_end.x - npc0_start.x) * (npc0_end.x - npc0_start.x) +
                           (npc0_end.z - npc0_start.z) * (npc0_end.z - npc0_start.z);
    check(moved_sq > 0.25f, "NPC patrols move deterministically over time");
    check(std::fabs(npc0_end.x) <= city.half_extent_m && std::fabs(npc0_end.z) <= city.half_extent_m,
          "NPC stays within city bounds");
}

void test_simulation_decisions_ticks_and_determinism()
{
    ns::country::CountryCatalog catalog{};
    check(ns::country::load_country_catalog(host_read_fn, const_cast<char*>(NS_TEST_DATA_DIR), catalog).ok,
          "catalog loads for sim test");
    ns::sim::SimulationConfig cfg{};
    check(ns::sim::load_sim_config(host_read_fn, const_cast<char*>(NS_TEST_DATA_DIR), cfg).ok,
          "sim config loads for sim test");

    ns::sim::GameSimulation sim_a;
    ns::sim::GameSimulation sim_b;
    sim_a.initialize(cfg, catalog.time_config, catalog.countries[0]);
    sim_b.initialize(cfg, catalog.time_config, catalog.countries[0]);

    // 1. Paused (0x) does not advance calendar or rng
    const std::int32_t init_day = sim_a.state().day;
    sim_a.advance_frame(1.0f, 0.0f);
    check(sim_a.state().day == init_day && sim_a.state().total_days_elapsed == 0U,
          "speed 0x does not advance simulation calendar");

    // 2. Apply identical policy decisions on both sim_a and sim_b
    auto apply_policies = [](ns::sim::GameSimulation& s) {
        s.adjust_tax_rate(-1);
        s.adjust_health_budget(1);
        s.toggle_health_program();
        s.adjust_education_budget(1);
        s.toggle_education_program();
    };
    apply_policies(sim_a);
    apply_policies(sim_b);

    check(sim_a.issue_presidential_briefing(), "first Palace briefing succeeds");
    check(!sim_a.issue_presidential_briefing(), "second immediate briefing blocked by cooldown");
    check(sim_b.issue_presidential_briefing(), "briefing parity on sim_b");

    // 3. Parliament faction voting
    const ns::sim::BillVoteResult vote_a = sim_a.vote_on_bill(0U);
    const ns::sim::BillVoteResult vote_b = sim_b.vote_on_bill(0U);
    check(vote_a.valid && vote_a.total_seats == catalog.countries[0].government.parliament_total_seats,
          "Parliament bill vote runs with country total seats");
    check(vote_a.coalition_yes == vote_b.coalition_yes &&
              vote_a.center_yes == vote_b.center_yes &&
              vote_a.opposition_yes == vote_b.opposition_yes &&
              vote_a.passed == vote_b.passed,
          "Parliament bill voting is seeded & bit-deterministic");

    // 4. Advance enough frames at 3x to cross >= 1 monthly tick (real_seconds_per_game_hour = 0.08 -> 1 month ~ 19.2s at 3x)
    const std::int32_t budget_before = sim_a.state().budget_units;
    bool fired_a = false;
    bool fired_b = false;
    for (int i = 0; i < 650; ++i)
    {
        if (sim_a.advance_frame(1.0f / 30.0f, 3.0f)) fired_a = true;
        if (sim_b.advance_frame(1.0f / 30.0f, 3.0f)) fired_b = true;
    }
    check(fired_a && fired_b, "monthly tick fires within expected game time");
    check(sim_a.state().total_months_elapsed >= 1U && sim_a.state().budget_units != budget_before,
          "monthly tick updates budget & HUD counters");

    // 5. Determinism comparison between sim_a and sim_b
    check(sim_a.state().rng_state == sim_b.state().rng_state &&
              sim_a.state().budget_units == sim_b.state().budget_units &&
              sim_a.state().approval == sim_b.state().approval &&
              sim_a.state().stability == sim_b.state().stability &&
              sim_a.state().day == sim_b.state().day &&
              sim_a.state().month == sim_b.state().month,
          "two simulations with identical inputs produce identical state");
}

} // namespace

int main()
{
    test_load_real_cities_and_sim_config();
    test_city_validator_rejects_invalid_city();
    test_city_world_collision_landmarks_and_npcs();
    test_simulation_decisions_ticks_and_determinism();

    if (g_failures != 0)
    {
        std::fprintf(stderr, "City & simulation tests failed: %d failure(s)\n", g_failures);
        return 1;
    }

    std::printf("All city world & simulation host tests passed.\n");
    return 0;
}
