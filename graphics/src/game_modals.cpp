#include "game_modals.hpp"

#include <raylib.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace ns::graphics
{

namespace
{

Color to_rl(const ns::country::RgbaColor& c)
{
    return Color{c.r, c.g, c.b, c.a};
}

ns::input::Rect compute_modal_panel(const ns::input::TouchLayout& touch_layout)
{
    const float left = touch_layout.safe_area.left;
    const float top = touch_layout.safe_area.top;
    const float right = touch_layout.safe_area.right;
    const float bottom = touch_layout.safe_area.bottom;

    const float usable_w = std::max(360.0f, touch_layout.screen_w - left - right);
    const float usable_h = std::max(280.0f, touch_layout.screen_h - top - bottom);

    const float pw = std::min(usable_w * 0.88f, 980.0f);
    const float ph = std::min(usable_h * 0.86f, 540.0f);
    return ns::input::Rect{
        left + (usable_w - pw) * 0.5f,
        top + (usable_h - ph) * 0.5f,
        pw,
        ph};
}

void draw_btn(const ns::input::Rect& r, const char* title, const char* sub, Color fill, Color border)
{
    const int rx = static_cast<int>(r.x);
    const int ry = static_cast<int>(r.y);
    const int rw = static_cast<int>(r.w);
    const int rh = static_cast<int>(r.h);
    DrawRectangle(rx, ry, rw, rh, fill);
    DrawRectangleLines(rx, ry, rw, rh, border);
    DrawText(title, rx + 14, ry + 16, 20, RAYWHITE);
    if (sub != nullptr && sub[0] != '\0')
    {
        DrawText(sub, rx + 14, ry + 46, 15, LIGHTGRAY);
    }
}

bool rect_hit(const ns::input::Rect& r, float px, float py)
{
    return r.contains(px, py);
}

struct PauseButtons
{
    ns::input::Rect resume;
    ns::input::Rect save;
    ns::input::Rect back;
};

PauseButtons get_pause_buttons(const ns::input::Rect& panel)
{
    const float bw = std::min(460.0f, panel.w - 60.0f);
    const float bh = 84.0f;
    const float bx = panel.x + (panel.w - bw) * 0.5f;
    const float y0 = panel.y + 92.0f;
    return PauseButtons{
        ns::input::Rect{bx, y0, bw, bh},
        ns::input::Rect{bx, y0 + 100.0f, bw, bh},
        ns::input::Rect{bx, y0 + 200.0f, bw, bh},
    };
}

struct LandmarkButtons
{
    ns::input::Rect close_btn;
    ns::input::Rect action_a;
    ns::input::Rect action_b;
    ns::input::Rect toggle_btn;
    ns::input::Rect bills[ns::sim::kMaxBills];
};

LandmarkButtons get_landmark_buttons(const ns::input::Rect& panel, std::size_t bill_count)
{
    LandmarkButtons b{};
    b.close_btn = ns::input::Rect{panel.x + panel.w - 176.0f, panel.y + 16.0f, 156.0f, 80.0f};
    b.action_a = ns::input::Rect{panel.x + 28.0f, panel.y + panel.h - 104.0f, 180.0f, 82.0f};
    b.action_b = ns::input::Rect{panel.x + 224.0f, panel.y + panel.h - 104.0f, 180.0f, 82.0f};
    b.toggle_btn = ns::input::Rect{panel.x + 424.0f, panel.y + panel.h - 104.0f, 290.0f, 82.0f};

    const float list_y = panel.y + 114.0f;
    const float row_h = 80.0f;
    const float row_gap = 10.0f;
    for (std::size_t i = 0; i < bill_count && i < 4U; ++i)
    {
        b.bills[i] = ns::input::Rect{
            panel.x + panel.w - 236.0f,
            list_y + static_cast<float>(i) * (row_h + row_gap),
            212.0f,
            row_h};
    }
    return b;
}

} // namespace

void draw_city_minimap(const ns::world::CityWorld& world,
                       const ns::character::PlayerController& player,
                       const ns::input::TouchLayout& touch_layout)
{
    const ns::world::CityMapData& city = world.map();
    const float mm_size = 176.0f;
    const float mx = touch_layout.screen_w - touch_layout.safe_area.right - mm_size;
    const float my = touch_layout.safe_area.top + 92.0f;

    const int ix = static_cast<int>(mx);
    const int iy = static_cast<int>(my);
    const int isz = static_cast<int>(mm_size);

    DrawRectangle(ix, iy, isz, isz, Color{14, 24, 34, 210});
    DrawRectangleLines(ix, iy, isz, isz, Color{110, 155, 205, 235});

    const float span = std::max(20.0f, city.half_extent_m * 2.0f);
    auto map_x = [&](float wx) -> float {
        return mx + ((wx + city.half_extent_m) / span) * mm_size;
    };
    auto map_y = [&](float wz) -> float {
        return my + ((wz + city.half_extent_m) / span) * mm_size;
    };

    // Roads
    for (std::size_t i = 0; i < city.road_count; ++i)
    {
        const ns::world::FlatRectDef& r = city.roads[i];
        const int rx = static_cast<int>(map_x(r.x - r.w * 0.5f));
        const int ry = static_cast<int>(map_y(r.z - r.d * 0.5f));
        const int rw = std::max(2, static_cast<int>((r.w / span) * mm_size));
        const int rh = std::max(2, static_cast<int>((r.d / span) * mm_size));
        DrawRectangle(rx, ry, rw, rh, Color{72, 82, 98, 220});
    }

    // City blocks
    for (std::size_t i = 0; i < city.building_count; ++i)
    {
        const ns::world::BuildingDef& b = city.buildings[i];
        const int bx = static_cast<int>(map_x(b.x - b.w * 0.5f));
        const int by = static_cast<int>(map_y(b.z - b.d * 0.5f));
        const int bw = std::max(2, static_cast<int>((b.w / span) * mm_size));
        const int bh = std::max(2, static_cast<int>((b.d / span) * mm_size));
        DrawRectangle(bx, by, bw, bh, Color{120, 132, 148, 175});
    }

    // 5 Color-coded Landmarks + short tag
    for (std::size_t i = 0; i < city.landmark_count; ++i)
    {
        const ns::world::LandmarkDef& lm = city.landmarks[i];
        const int lx = static_cast<int>(map_x(lm.x));
        const int ly = static_cast<int>(map_y(lm.z));
        DrawRectangle(lx - 6, ly - 6, 12, 12, to_rl(lm.color));
        DrawRectangleLines(lx - 6, ly - 6, 12, 12, WHITE);
        DrawText(lm.short_tag, lx - 10, ly + 7, 10, RAYWHITE);
    }

    // NPCs
    const ns::world::NpcRuntimeState* npcs = world.npc_states();
    for (std::size_t i = 0; i < city.npc_count && i < ns::world::kMaxNpcs; ++i)
    {
        const int nx = static_cast<int>(map_x(npcs[i].pos.x));
        const int ny = static_cast<int>(map_y(npcs[i].pos.z));
        DrawCircle(nx, ny, 2.5f, to_rl(city.npcs[i].color));
    }

    // President marker + heading tick
    const ns::core::Vec3& p = player.position();
    const float px = map_x(p.x);
    const float py = map_y(p.z);
    const float rad = player.facing_yaw_deg() * 0.0174532925f;
    const float fx = std::sin(rad);
    const float fz = -std::cos(rad);
    DrawLineEx(Vector2{px, py}, Vector2{px + fx * 10.0f, py + fz * 10.0f}, 2.0f, GOLD);
    DrawCircle(static_cast<int>(px), static_cast<int>(py), 4.5f, GOLD);
    DrawCircleLines(static_cast<int>(px), static_cast<int>(py), 5.0f, WHITE);
    DrawText("MINIMAP", ix + 6, iy + 4, 12, SKYBLUE);
}

void draw_active_modal(const ModalUiState& modal,
                       const ns::world::CityMapData& city,
                       const ns::country::CountrySessionState& session,
                       const ns::sim::GameSimulation& sim,
                       const ns::input::TouchLayout& touch_layout,
                       ns::input::Rect& out_panel_rect)
{
    if (modal.kind == ActiveModalKind::None)
    {
        out_panel_rect = ns::input::Rect{};
        return;
    }

    DrawRectangle(0, 0, static_cast<int>(touch_layout.screen_w), static_cast<int>(touch_layout.screen_h), Color{6, 10, 18, 155});

    out_panel_rect = compute_modal_panel(touch_layout);
    const int px = static_cast<int>(out_panel_rect.x);
    const int py = static_cast<int>(out_panel_rect.y);
    const int pw = static_cast<int>(out_panel_rect.w);
    const int ph = static_cast<int>(out_panel_rect.h);

    DrawRectangle(px, py, pw, ph, Color{18, 28, 42, 245});
    DrawRectangleLinesEx(Rectangle{out_panel_rect.x, out_panel_rect.y, out_panel_rect.w, out_panel_rect.h}, 2.0f, Color{115, 165, 225, 255});

    if (modal.kind == ActiveModalKind::PauseMenu)
    {
        DrawText("MENU JEDA  |  NATION SIMULATOR", px + 28, py + 24, 26, RAYWHITE);
        const PauseButtons pb = get_pause_buttons(out_panel_rect);
        draw_btn(pb.resume, "LANJUT BERMAIN", "Kembali ke kota & jalankan simulasi", Color{40, 118, 76, 235}, WHITE);
        draw_btn(pb.save, "SIMPAN PERMAINAN (SLOT 1)", "Tulis atomik .tmp -> .sav + CRC32 + .bak", Color{46, 84, 134, 235}, SKYBLUE);
        draw_btn(pb.back, "KEMBALI KE PILIH NEGARA", "Keluar ke layar utama (simpan dulu jika perlu)", Color{122, 54, 54, 235}, Color{235, 150, 150, 255});

        if (modal.feedback_msg[0] != '\0')
        {
            DrawText(modal.feedback_msg, px + 28, py + ph - 48, 20, modal.feedback_ok ? GREEN : RED);
        }
        return;
    }

    if (modal.active_landmark_index >= city.landmark_count)
    {
        return;
    }
    const ns::world::LandmarkDef& lm = city.landmarks[modal.active_landmark_index];
    const ns::sim::SimRuntimeState& st = sim.state();
    const ns::sim::SimulationConfig& cfg = sim.config();
    const ns::sim::MonthlyForecast fc = sim.compute_monthly_forecast();
    const LandmarkButtons lb = get_landmark_buttons(out_panel_rect, st.bill_count);

    DrawRectangle(px, py, pw, 10, to_rl(lm.color));
    DrawText(TextFormat("[%s] %s", lm.short_tag, lm.label), px + 26, py + 26, 26, GOLD);
    DrawText(TextFormat("Tgl %02d/%02d/%04d  |  Anggaran: %d  |  Approval: %d%%  |  Stabilitas: %d%%",
                        st.day, st.month, st.year, st.budget_units, st.approval, st.stability),
             px + 26,
             py + 62,
             18,
             SKYBLUE);
    draw_btn(lb.close_btn, "TUTUP", "Kembali ke kota", Color{88, 52, 52, 230}, LIGHTGRAY);

    const int body_x = px + 28;
    const int body_y = py + 114;

    if (lm.kind == ns::world::LandmarkKind::FinanceMinistry)
    {
        DrawText("KEBIJAKAN PAJAK & PROYEKSI ANGGARAN BULANAN", body_x, body_y, 21, RAYWHITE);
        DrawText(TextFormat("Tarif Pajak Saat Ini : %d%%   (Batas Data: %d%% - %d%%, Optimum Laffer: %d%%)",
                            st.tax_rate_pct, cfg.tax_min_pct, cfg.tax_max_pct, cfg.tax_optimum_pct),
                 body_x, body_y + 38, 19, GOLD);
        DrawText(TextFormat("Proyeksi Penerimaan / Bulan : +%d unit", fc.revenue_units),
                 body_x, body_y + 74, 19, Color{135, 235, 175, 255});
        DrawText(TextFormat("Proyeksi Belanja / Bulan    : -%d unit", fc.expense_units),
                 body_x, body_y + 104, 19, Color{245, 165, 145, 255});
        DrawText(TextFormat("Saldo Bersih / Bulan        : %+d unit  |  Est. Approval/bln: %+d%%",
                            fc.net_units, fc.projected_approval_delta),
                 body_x, body_y + 134, 19, fc.net_units >= 0 ? GREEN : RED);
        DrawText("(Semua koefisien dihitung dari assets/data/simulation_config.json)", body_x, body_y + 174, 16, LIGHTGRAY);

        draw_btn(lb.action_a, "PAJAK -2%", "Naikkan approval", Color{48, 86, 126, 230}, SKYBLUE);
        draw_btn(lb.action_b, "PAJAK +2%", "Tambah penerimaan", Color{118, 78, 44, 230}, GOLD);
    }
    else if (lm.kind == ns::world::LandmarkKind::HealthMinistry)
    {
        DrawText("ALOKASI ANGGARAN & PROGRAM KESEHATAN", body_x, body_y, 21, RAYWHITE);
        DrawText(TextFormat("Alokasi Kesehatan : %d%%  (Batas: %d%% - %d%%)",
                            st.health_budget_pct, cfg.ministry_budget_min_pct, cfg.ministry_budget_max_pct),
                 body_x, body_y + 38, 19, GOLD);
        DrawText(TextFormat("Program Unggulan  : %s [%s]",
                            cfg.health_program_name,
                            st.health_program_active ? "AKTIF" : "NONAKTIF"),
                 body_x, body_y + 74, 19, st.health_program_active ? GREEN : LIGHTGRAY);
        DrawText(TextFormat("Biaya Program: %d/bulan  |  Dampak Bulanan: +%.1f App, +%.1f Stab",
                            cfg.health_program_cost_units,
                            static_cast<double>(cfg.health_program_approval_gain),
                            static_cast<double>(cfg.health_program_stability_gain)),
                 body_x, body_y + 106, 18, SKYBLUE);
        DrawText(TextFormat("Proyeksi Netto Negara: %+d/bln | Proyeksi Approval: %+d%%/bln",
                            fc.net_units, fc.projected_approval_delta),
                 body_x, body_y + 142, 18, RAYWHITE);

        draw_btn(lb.action_a, "ALOKASI -2%", "Hemat belanja", Color{88, 68, 52, 230}, LIGHTGRAY);
        draw_btn(lb.action_b, "ALOKASI +2%", "Tingkatkan layanan", Color{42, 110, 78, 230}, WHITE);
        draw_btn(lb.toggle_btn,
                 st.health_program_active ? "MATIKAN PROGRAM" : "AKTIFKAN PROGRAM",
                 cfg.health_program_name,
                 st.health_program_active ? Color{130, 62, 54, 235} : Color{40, 128, 84, 235},
                 GOLD);
    }
    else if (lm.kind == ns::world::LandmarkKind::EducationMinistry)
    {
        DrawText("ALOKASI ANGGARAN & PROGRAM PENDIDIKAN", body_x, body_y, 21, RAYWHITE);
        DrawText(TextFormat("Alokasi Pendidikan : %d%%  (Batas: %d%% - %d%%)",
                            st.education_budget_pct, cfg.ministry_budget_min_pct, cfg.ministry_budget_max_pct),
                 body_x, body_y + 38, 19, GOLD);
        DrawText(TextFormat("Program Unggulan   : %s [%s]",
                            cfg.education_program_name,
                            st.education_program_active ? "AKTIF" : "NONAKTIF"),
                 body_x, body_y + 74, 19, st.education_program_active ? GREEN : LIGHTGRAY);
        DrawText(TextFormat("Biaya Program: %d/bulan  |  Dampak Bulanan: +%.1f App, +%.1f Stab",
                            cfg.education_program_cost_units,
                            static_cast<double>(cfg.education_program_approval_gain),
                            static_cast<double>(cfg.education_program_stability_gain)),
                 body_x, body_y + 106, 18, SKYBLUE);
        DrawText(TextFormat("Proyeksi Netto Negara: %+d/bln | Proyeksi Stabilitas: %+d%%/bln",
                            fc.net_units, fc.projected_stability_delta),
                 body_x, body_y + 142, 18, RAYWHITE);

        draw_btn(lb.action_a, "ALOKASI -2%", "Hemat belanja", Color{88, 68, 52, 230}, LIGHTGRAY);
        draw_btn(lb.action_b, "ALOKASI +2%", "Perluas sekolah", Color{42, 110, 78, 230}, WHITE);
        draw_btn(lb.toggle_btn,
                 st.education_program_active ? "MATIKAN PROGRAM" : "AKTIFKAN PROGRAM",
                 cfg.education_program_name,
                 st.education_program_active ? Color{130, 62, 54, 235} : Color{40, 128, 84, 235},
                 GOLD);
    }
    else if (lm.kind == ns::world::LandmarkKind::Parliament)
    {
        DrawText(TextFormat("SIDANG RUU PARLEMEN  (Total %d Kursi, Koalisi %d Kursi)",
                            st.parliament_total_seats, st.coalition_seats),
                 body_x, body_y - 10, 19, RAYWHITE);

        for (std::size_t i = 0; i < st.bill_count && i < 4U; ++i)
        {
            const ns::sim::BillDef& bill = cfg.bills[i];
            const ns::sim::BillStatus bs = st.bill_states[i];
            const int ry = static_cast<int>(lb.bills[i].y);

            const char* status_txt = (bs == ns::sim::BillStatus::Passed)
                                         ? "DISAHKAN"
                                         : (bs == ns::sim::BillStatus::Rejected ? "DITOLAK" : "MENUNGGU");
            const Color status_col = (bs == ns::sim::BillStatus::Passed)
                                         ? GREEN
                                         : (bs == ns::sim::BillStatus::Rejected ? RED : GOLD);

            DrawRectangle(body_x, ry, pw - 290, 80, Color{24, 38, 56, 225});
            DrawRectangleLines(body_x, ry, pw - 290, 80, Color{80, 118, 165, 220});
            DrawText(TextFormat("%s  [%s]", bill.title, status_txt), body_x + 12, ry + 10, 19, status_col);
            DrawText(TextFormat("%s  (Biaya Awal: %d)", bill.summary, bill.upfront_cost_units),
                     body_x + 12, ry + 42, 16, LIGHTGRAY);

            if (bs == ns::sim::BillStatus::Pending)
            {
                draw_btn(lb.bills[i], "VOTING RUU", "Hitung suara fraksi", Color{46, 98, 146, 235}, WHITE);
            }
            else
            {
                draw_btn(lb.bills[i], status_txt, "Selesai divoting", Color{40, 48, 60, 200}, GRAY);
            }
        }

        if (st.last_vote.valid)
        {
            if (st.last_vote.insufficient_funds)
            {
                DrawText("Voting dibatalkan: anggaran negara tidak cukup untuk biaya awal RUU.",
                         body_x, py + ph - 52, 18, RED);
            }
            else
            {
                DrawText(TextFormat("Hasil Voting: %s (%d/%d) | Koalisi %d/%d | Tengah %d/%d | Oposisi %d/%d",
                                    st.last_vote.passed ? "LOLOS" : "DITOLAK",
                                    st.last_vote.total_yes, st.last_vote.total_seats,
                                    st.last_vote.coalition_yes, st.last_vote.coalition_total,
                                    st.last_vote.center_yes, st.last_vote.center_total,
                                    st.last_vote.opposition_yes, st.last_vote.opposition_total),
                         body_x, py + ph - 52, 17, st.last_vote.passed ? GREEN : ORANGE);
            }
        }
    }
    else // Palace briefing
    {
        const ns::country::CountryData* ac = session.active_country();
        DrawText("BRIEFING EKSEKUTIF ISTANA PRESIDEN", body_x, body_y, 21, RAYWHITE);
        DrawText(TextFormat("Sapaan Protokol: \"%s\"", session.npc_greeting), body_x, body_y + 38, 18, GOLD);
        DrawText(TextFormat("Negara: %s (%s)  |  Hari Berjalan: %u hari (%u bulan)",
                            (ac != nullptr) ? ac->profile.name : "-",
                            city.city_name,
                            static_cast<unsigned>(st.total_days_elapsed),
                            static_cast<unsigned>(st.total_months_elapsed)),
                 body_x, body_y + 72, 18, SKYBLUE);
        DrawText(TextFormat("Bulan Lalu: Pendapatan +%d, Belanja -%d, Netto %+d",
                            st.last_monthly_revenue, st.last_monthly_expense, st.last_monthly_net),
                 body_x, body_y + 106, 18, RAYWHITE);
        DrawText(TextFormat("Bulan Ini (Est.): Pendapatan +%d, Belanja -%d, Netto %+d",
                            fc.revenue_units, fc.expense_units, fc.net_units),
                 body_x, body_y + 138, 18, fc.net_units >= 0 ? GREEN : Color{255, 160, 140, 255});

        std::int32_t passed_bills = 0;
        for (std::size_t i = 0; i < st.bill_count; ++i)
        {
            if (st.bill_states[i] == ns::sim::BillStatus::Passed) ++passed_bills;
        }
        DrawText(TextFormat("Program Aktif: Kesehatan [%s], Pendidikan [%s]  |  UU Disahkan: %d/%u",
                            st.health_program_active ? "YA" : "TIDAK",
                            st.education_program_active ? "YA" : "TIDAK",
                            passed_bills,
                            static_cast<unsigned>(st.bill_count)),
                 body_x, body_y + 174, 17, LIGHTGRAY);

        draw_btn(lb.toggle_btn,
                 (st.briefing_cooldown_days == 0) ? "PIDATO KENEGARAAN" : "COOLDOWN BRIEFING",
                 (st.briefing_cooldown_days == 0)
                     ? TextFormat("+%d%% approval rakyat", cfg.briefing_approval_pulse)
                     : TextFormat("Tunggu %d hari lagi", st.briefing_cooldown_days),
                 (st.briefing_cooldown_days == 0) ? Color{44, 114, 82, 235} : Color{56, 62, 74, 210},
                 GOLD);
    }

    if (modal.feedback_msg[0] != '\0')
    {
        DrawText(modal.feedback_msg, body_x, py + ph - 26, 17, modal.feedback_ok ? GREEN : RED);
    }
}

ModalActionResult handle_modal_tap(ModalUiState& modal,
                                   const ns::world::CityMapData& city,
                                   ns::sim::GameSimulation& sim,
                                   const ns::input::TouchLayout& touch_layout,
                                   float tap_x,
                                   float tap_y)
{
    if (modal.kind == ActiveModalKind::None)
    {
        return ModalActionResult::None;
    }

    const ns::input::Rect panel = compute_modal_panel(touch_layout);
    if (modal.kind == ActiveModalKind::PauseMenu)
    {
        const PauseButtons pb = get_pause_buttons(panel);
        if (rect_hit(pb.resume, tap_x, tap_y))
        {
            modal.kind = ActiveModalKind::None;
            modal.feedback_msg[0] = '\0';
            return ModalActionResult::CloseModal;
        }
        if (rect_hit(pb.save, tap_x, tap_y))
        {
            return ModalActionResult::SaveRequested;
        }
        if (rect_hit(pb.back, tap_x, tap_y))
        {
            modal.kind = ActiveModalKind::None;
            modal.feedback_msg[0] = '\0';
            return ModalActionResult::ReturnToCountrySelect;
        }
        return ModalActionResult::None;
    }

    if (modal.active_landmark_index >= city.landmark_count)
    {
        return ModalActionResult::None;
    }
    const ns::world::LandmarkDef& lm = city.landmarks[modal.active_landmark_index];
    const LandmarkButtons lb = get_landmark_buttons(panel, sim.state().bill_count);

    if (rect_hit(lb.close_btn, tap_x, tap_y))
    {
        modal.kind = ActiveModalKind::None;
        modal.feedback_msg[0] = '\0';
        return ModalActionResult::CloseModal;
    }

    if (lm.kind == ns::world::LandmarkKind::FinanceMinistry)
    {
        if (rect_hit(lb.action_a, tap_x, tap_y))
        {
            sim.adjust_tax_rate(-1);
            std::snprintf(modal.feedback_msg, sizeof(modal.feedback_msg), "Pajak diturunkan -> %d%%", sim.state().tax_rate_pct);
            modal.feedback_ok = true;
            return ModalActionResult::PolicyMutated;
        }
        if (rect_hit(lb.action_b, tap_x, tap_y))
        {
            sim.adjust_tax_rate(+1);
            std::snprintf(modal.feedback_msg, sizeof(modal.feedback_msg), "Pajak dinaikkan -> %d%%", sim.state().tax_rate_pct);
            modal.feedback_ok = true;
            return ModalActionResult::PolicyMutated;
        }
    }
    else if (lm.kind == ns::world::LandmarkKind::HealthMinistry)
    {
        if (rect_hit(lb.action_a, tap_x, tap_y))
        {
            sim.adjust_health_budget(-1);
            std::snprintf(modal.feedback_msg, sizeof(modal.feedback_msg), "Alokasi Kesehatan -> %d%%", sim.state().health_budget_pct);
            modal.feedback_ok = true;
            return ModalActionResult::PolicyMutated;
        }
        if (rect_hit(lb.action_b, tap_x, tap_y))
        {
            sim.adjust_health_budget(+1);
            std::snprintf(modal.feedback_msg, sizeof(modal.feedback_msg), "Alokasi Kesehatan -> %d%%", sim.state().health_budget_pct);
            modal.feedback_ok = true;
            return ModalActionResult::PolicyMutated;
        }
        if (rect_hit(lb.toggle_btn, tap_x, tap_y))
        {
            sim.toggle_health_program();
            std::snprintf(modal.feedback_msg, sizeof(modal.feedback_msg),
                          sim.state().health_program_active ? "Program Kesehatan DIAKTIFKAN" : "Program Kesehatan DINONAKTIFKAN");
            modal.feedback_ok = true;
            return ModalActionResult::PolicyMutated;
        }
    }
    else if (lm.kind == ns::world::LandmarkKind::EducationMinistry)
    {
        if (rect_hit(lb.action_a, tap_x, tap_y))
        {
            sim.adjust_education_budget(-1);
            std::snprintf(modal.feedback_msg, sizeof(modal.feedback_msg), "Alokasi Pendidikan -> %d%%", sim.state().education_budget_pct);
            modal.feedback_ok = true;
            return ModalActionResult::PolicyMutated;
        }
        if (rect_hit(lb.action_b, tap_x, tap_y))
        {
            sim.adjust_education_budget(+1);
            std::snprintf(modal.feedback_msg, sizeof(modal.feedback_msg), "Alokasi Pendidikan -> %d%%", sim.state().education_budget_pct);
            modal.feedback_ok = true;
            return ModalActionResult::PolicyMutated;
        }
        if (rect_hit(lb.toggle_btn, tap_x, tap_y))
        {
            sim.toggle_education_program();
            std::snprintf(modal.feedback_msg, sizeof(modal.feedback_msg),
                          sim.state().education_program_active ? "Program Pendidikan DIAKTIFKAN" : "Program Pendidikan DINONAKTIFKAN");
            modal.feedback_ok = true;
            return ModalActionResult::PolicyMutated;
        }
    }
    else if (lm.kind == ns::world::LandmarkKind::Parliament)
    {
        for (std::size_t i = 0; i < sim.state().bill_count && i < 4U; ++i)
        {
            if (rect_hit(lb.bills[i], tap_x, tap_y))
            {
                const ns::sim::BillVoteResult vr = sim.vote_on_bill(i);
                if (!vr.valid)
                {
                    std::snprintf(modal.feedback_msg, sizeof(modal.feedback_msg), "RUU ini sudah selesai divoting.");
                    modal.feedback_ok = false;
                }
                else if (vr.insufficient_funds)
                {
                    std::snprintf(modal.feedback_msg, sizeof(modal.feedback_msg), "Anggaran tidak cukup!");
                    modal.feedback_ok = false;
                }
                else
                {
                    std::snprintf(modal.feedback_msg, sizeof(modal.feedback_msg),
                                  vr.passed ? "RUU DISAHKAN oleh Parlemen!" : "RUU DITOLAK dalam voting.");
                    modal.feedback_ok = vr.passed;
                }
                return ModalActionResult::PolicyMutated;
            }
        }
    }
    else // Palace briefing
    {
        if (rect_hit(lb.toggle_btn, tap_x, tap_y))
        {
            const bool did = sim.issue_presidential_briefing();
            std::snprintf(modal.feedback_msg, sizeof(modal.feedback_msg),
                          did ? "Pidato disampaikan! Approval rakyat meningkat." : "Masih cooldown briefing.");
            modal.feedback_ok = did;
            return ModalActionResult::PolicyMutated;
        }
    }

    return ModalActionResult::None;
}

} // namespace ns::graphics
