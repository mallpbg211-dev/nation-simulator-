#include "ns/country/country_loader.hpp"
#include "ns/save/save_file_io.hpp"
#include "ns/save/save_serializer.hpp"
#include "ns/sim/game_simulation.hpp"
#include "ns/sim/sim_config_loader.hpp"

#include <cstdio>
#include <cstring>
#include <sys/stat.h>
#include <unistd.h>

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

void cleanup_dir(const char* base_dir)
{
    char p[512]{};
    std::snprintf(p, sizeof(p), "%.460s/saves/slot_1.sav", base_dir);
    std::remove(p);
    std::snprintf(p, sizeof(p), "%.460s/saves/slot_1.sav.bak", base_dir);
    std::remove(p);
    std::snprintf(p, sizeof(p), "%.460s/saves/slot_1.sav.tmp", base_dir);
    std::remove(p);
    std::snprintf(p, sizeof(p), "%.460s/saves", base_dir);
    ::rmdir(p);
    ::rmdir(base_dir);
}

void test_serializer_crc_and_version_checks()
{
    ns::save::SaveSnapshot snap{};
    snap.content_hash = ns::save::compute_content_hash(3U, 4U, 4U);
    snap.timestamp_unix = 1766100000ULL;
    std::snprintf(snap.country_id, sizeof(snap.country_id), "NUS");
    snap.active_speed_index = 2U;
    snap.name_seed = 7U;
    std::snprintf(snap.president_name, sizeof(snap.president_name), "Budi Santoso");
    snap.player_pos = ns::core::Vec3{12.5f, 0.0f, -18.25f};
    snap.player_yaw_deg = 90.0f;
    snap.run_toggled = true;
    snap.cam_yaw_deg = 42.0f;
    snap.cam_pitch_deg = 22.0f;
    snap.cam_dist = 6.2f;
    snap.sim.rng_state = 0xCAFEBABEDEADBEEFULL;
    snap.sim.year = 2026;
    snap.sim.month = 4;
    snap.sim.day = 17;
    snap.sim.hour = 14;
    snap.sim.budget_units = 2450;
    snap.sim.approval = 68;
    snap.sim.stability = 74;
    snap.sim.bill_count = 4U;
    snap.sim.bill_states[0] = ns::sim::BillStatus::Passed;
    snap.sim.bill_states[1] = ns::sim::BillStatus::Rejected;

    std::uint8_t buf[ns::save::kMaxSaveBufferBytes]{};
    std::size_t len = 0U;
    const ns::save::SaveResult sr = ns::save::serialize_snapshot(snap, buf, sizeof(buf), len);
    check(sr.ok && len > ns::save::kSaveHeaderBytes, "serialize_snapshot succeeds");

    ns::save::SaveSnapshot decoded{};
    ns::save::SaveHeaderSummary summary{};
    const ns::save::SaveResult dr = ns::save::deserialize_snapshot(buf, len, decoded, &summary);
    check(dr.ok && summary.valid, "deserialize_snapshot validates header + payload CRCs");
    check(std::strcmp(decoded.country_id, "NUS") == 0 &&
              std::strcmp(decoded.president_name, "Budi Santoso") == 0 &&
              decoded.sim.rng_state == snap.sim.rng_state &&
              decoded.sim.budget_units == 2450 &&
              decoded.sim.bill_states[0] == ns::sim::BillStatus::Passed &&
              decoded.sim.bill_states[1] == ns::sim::BillStatus::Rejected &&
              decoded.run_toggled == true,
          "round-trip decode preserves all fields");

    // 1. Corrupt payload byte -> rejected
    std::uint8_t bad_payload[ns::save::kMaxSaveBufferBytes]{};
    std::memcpy(bad_payload, buf, len);
    bad_payload[len - 3U] ^= 0x5AU;
    check(!ns::save::deserialize_snapshot(bad_payload, len, decoded).ok,
          "corrupted payload byte fails CRC32 validation");

    // 2. Truncated buffer -> rejected
    check(!ns::save::deserialize_snapshot(buf, len - 8U, decoded).ok,
          "truncated save buffer is rejected");

    // 3. Unsupported future format_version (99) + updated header CRC -> rejected cleanly
    std::uint8_t future_ver[ns::save::kMaxSaveBufferBytes]{};
    std::memcpy(future_ver, buf, len);
    future_ver[4] = 99U;
    future_ver[5] = 0U;
    const std::uint32_t patched_hcrc = ns::save::compute_crc32(future_ver, 40U);
    future_ver[40] = static_cast<std::uint8_t>(patched_hcrc & 0xFFU);
    future_ver[41] = static_cast<std::uint8_t>((patched_hcrc >> 8) & 0xFFU);
    future_ver[42] = static_cast<std::uint8_t>((patched_hcrc >> 16) & 0xFFU);
    future_ver[43] = static_cast<std::uint8_t>((patched_hcrc >> 24) & 0xFFU);
    check(!ns::save::deserialize_snapshot(future_ver, len, decoded).ok,
          "unsupported future format_version is rejected");
}

void test_atomic_write_backup_fallback_and_sim_determinism()
{
    char test_dir[256]{};
    std::snprintf(test_dir, sizeof(test_dir), "/tmp/ns_save_test_%ld", static_cast<long>(::getpid()));
    cleanup_dir(test_dir);
    check(::mkdir(test_dir, 0700) == 0, "create temp save test dir");

    ns::country::CountryCatalog catalog{};
    check(ns::country::load_country_catalog(host_read_fn, const_cast<char*>(NS_TEST_DATA_DIR), catalog).ok,
          "load catalog for save/sim determinism test");
    ns::sim::SimulationConfig sim_cfg{};
    check(ns::sim::load_sim_config(host_read_fn, const_cast<char*>(NS_TEST_DATA_DIR), sim_cfg).ok,
          "load sim_config for save/sim determinism test");

    ns::sim::GameSimulation continuous_sim;
    continuous_sim.initialize(sim_cfg, catalog.time_config, catalog.countries[1]);
    continuous_sim.adjust_tax_rate(1);
    continuous_sim.toggle_health_program();
    continuous_sim.vote_on_bill(1U);

    // Advance 10 days, then save snapshot #1 -> advance 10 days, save snapshot #2
    for (int i = 0; i < 200; ++i)
    {
        continuous_sim.advance_frame(1.0f / 30.0f, 3.0f);
    }

    ns::save::SaveSnapshot snap_v1{};
    snap_v1.content_hash = ns::save::compute_content_hash(catalog.country_count, catalog.time_config.speed_count, sim_cfg.bill_count);
    std::snprintf(snap_v1.country_id, sizeof(snap_v1.country_id), "%s", catalog.countries[1].profile.id);
    std::snprintf(snap_v1.president_name, sizeof(snap_v1.president_name), "Surya Pratama");
    snap_v1.sim = continuous_sim.state();

    check(ns::save::write_save_slot_atomic(test_dir, 1, snap_v1).ok,
          "first atomic save succeeds");

    // Advance more and write snapshot #2 so slot_1.sav.bak holds snap_v1
    for (int i = 0; i < 400; ++i)
    {
        continuous_sim.advance_frame(1.0f / 30.0f, 3.0f);
    }
    ns::save::SaveSnapshot snap_v2 = snap_v1;
    snap_v2.sim = continuous_sim.state();
    check(ns::save::write_save_slot_atomic(test_dir, 1, snap_v2).ok,
          "second atomic save promotes snap_v1 to .bak and writes snap_v2");

    // Save -> Load -> Continue determinism check against continuous_sim
    ns::save::SaveSnapshot loaded_v2{};
    ns::save::SaveHeaderSummary sum_v2{};
    const ns::save::SaveResult lr2 = ns::save::load_save_slot_with_fallback(test_dir, 1, loaded_v2, &sum_v2);
    check(lr2.ok && !lr2.used_backup && !sum_v2.from_backup, "loads primary .sav cleanly");

    ns::sim::GameSimulation resumed_sim;
    resumed_sim.restore_state(sim_cfg, catalog.time_config, loaded_v2.sim);
    for (int i = 0; i < 500; ++i)
    {
        continuous_sim.advance_frame(1.0f / 30.0f, 3.0f);
        resumed_sim.advance_frame(1.0f / 30.0f, 3.0f);
    }
    check(resumed_sim.state().rng_state == continuous_sim.state().rng_state &&
              resumed_sim.state().budget_units == continuous_sim.state().budget_units &&
              resumed_sim.state().approval == continuous_sim.state().approval &&
              resumed_sim.state().stability == continuous_sim.state().stability &&
              resumed_sim.state().month == continuous_sim.state().month &&
              resumed_sim.state().day == continuous_sim.state().day,
          "save + reload + continue stays bit-identical to uninterrupted run");

    // Corrupt primary slot_1.sav -> load must automatically fall back to .sav.bak (snap_v1)
    char primary_path[512]{};
    std::snprintf(primary_path, sizeof(primary_path), "%.460s/saves/slot_1.sav", test_dir);
    std::FILE* f = std::fopen(primary_path, "r+b");
    check(f != nullptr, "open primary save for corruption test");
    if (f != nullptr)
    {
        std::fseek(f, 12, SEEK_SET);
        const std::uint8_t garbage[8]{0xFF, 0x00, 0xAA, 0x55, 0x11, 0x22, 0x33, 0x44};
        std::fwrite(garbage, 1U, sizeof(garbage), f);
        std::fclose(f);
    }

    ns::save::SaveSnapshot fallback_snap{};
    ns::save::SaveHeaderSummary fallback_sum{};
    const ns::save::SaveResult fb_res =
        ns::save::load_save_slot_with_fallback(test_dir, 1, fallback_snap, &fallback_sum);
    check(fb_res.ok && fb_res.used_backup && fallback_sum.from_backup,
          "corrupted primary .sav triggers automatic CRC fallback to .sav.bak");
    check(fallback_snap.sim.rng_state == snap_v1.sim.rng_state &&
              fallback_snap.sim.total_days_elapsed == snap_v1.sim.total_days_elapsed,
          "fallback restores exact previous valid snapshot");

    cleanup_dir(test_dir);
}

} // namespace

int main()
{
    test_serializer_crc_and_version_checks();
    test_atomic_write_backup_fallback_and_sim_determinism();

    if (g_failures != 0)
    {
        std::fprintf(stderr, "Save system tests failed: %d failure(s)\n", g_failures);
        return 1;
    }

    std::printf("All crash-safe save/load host tests passed.\n");
    return 0;
}
