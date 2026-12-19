#include "ns/sim/game_simulation.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace ns::sim
{

namespace
{

std::uint64_t hash_country_id(const char* id)
{
    std::uint64_t h = 0x9E3779B97F4A7C15ULL;
    if (id == nullptr) return h;
    for (std::size_t i = 0; id[i] != '\0'; ++i)
    {
        h ^= static_cast<std::uint64_t>(static_cast<unsigned char>(id[i]));
        h *= 0xBF58476D1CE4E5B9ULL;
    }
    return h;
}

std::int32_t round_to_i32(float v)
{
    return static_cast<std::int32_t>(std::lround(v));
}

} // namespace

void GameSimulation::initialize(const SimulationConfig& cfg,
                                const ns::country::TimeConfig& time_cfg,
                                const ns::country::CountryData& country)
{
    cfg_ = cfg;
    time_cfg_ = time_cfg;
    st_ = SimRuntimeState{};

    st_.rng_state = static_cast<std::uint64_t>(cfg.initial_seed) ^ hash_country_id(country.profile.id);
    if (st_.rng_state == 0ULL) st_.rng_state = 0x123456789ABCDEF0ULL;

    st_.year = cfg.start_year;
    st_.month = cfg.start_month;
    st_.day = cfg.start_day;
    st_.hour = 8;

    st_.budget_units = country.economy.starting_budget_units;
    st_.base_revenue_units = country.economy.monthly_revenue_units;
    st_.base_expense_units = country.economy.monthly_expense_units;
    st_.base_tax_rate_pct = country.economy.tax_rate_pct;
    st_.tax_rate_pct = std::clamp(country.economy.tax_rate_pct, cfg.tax_min_pct, cfg.tax_max_pct);
    st_.health_budget_pct = std::clamp(
        country.economy.health_budget_pct, cfg.ministry_budget_min_pct, cfg.ministry_budget_max_pct);
    st_.education_budget_pct = std::clamp(
        country.economy.education_budget_pct, cfg.ministry_budget_min_pct, cfg.ministry_budget_max_pct);

    st_.approval = std::clamp(country.government.approval_initial, 0, 100);
    st_.stability = std::clamp(country.government.stability_initial, 0, 100);
    st_.parliament_total_seats = std::max(10, country.government.parliament_total_seats);
    st_.coalition_seats =
        std::clamp(country.government.governing_coalition_seats, 0, st_.parliament_total_seats);

    st_.bill_count = std::min(cfg.bill_count, kMaxBills);
    for (std::size_t i = 0; i < st_.bill_count; ++i)
    {
        st_.bill_states[i] = BillStatus::Pending;
    }

    const MonthlyForecast f = compute_monthly_forecast();
    st_.last_monthly_revenue = f.revenue_units;
    st_.last_monthly_expense = f.expense_units;
    st_.last_monthly_net = f.net_units;
}

void GameSimulation::restore_state(const SimulationConfig& cfg,
                                   const ns::country::TimeConfig& time_cfg,
                                   const SimRuntimeState& saved)
{
    cfg_ = cfg;
    time_cfg_ = time_cfg;
    st_ = saved;
    st_.bill_count = std::min(st_.bill_count, std::min(cfg.bill_count, kMaxBills));
    if (st_.bill_count == 0)
    {
        st_.bill_count = std::min(cfg.bill_count, kMaxBills);
    }
}

bool GameSimulation::advance_frame(float raw_dt_sec, float speed_multiplier)
{
    if (raw_dt_sec <= 0.0f) return false;
    const float dt = std::min(raw_dt_sec, 0.05f);
    st_.fixed_accum_sec += dt;

    const std::uint32_t months_before = st_.total_months_elapsed;
    while (st_.fixed_accum_sec >= kFixedSimStepSec)
    {
        st_.fixed_accum_sec -= kFixedSimStepSec;
        step_fixed(speed_multiplier);
    }
    return st_.total_months_elapsed > months_before;
}

void GameSimulation::step_fixed(float speed_multiplier)
{
    if (speed_multiplier <= 0.0f)
    {
        return;
    }
    st_.play_time_sec += kFixedSimStepSec;

    const float sec_per_hour = std::max(0.01f, time_cfg_.real_seconds_per_game_hour);
    st_.hour_progress += (speed_multiplier * kFixedSimStepSec) / sec_per_hour;

    while (st_.hour_progress >= 1.0f)
    {
        st_.hour_progress -= 1.0f;
        st_.hour += 1;
        if (st_.hour >= 24)
        {
            st_.hour = 0;
            on_daily_tick();
        }
    }
}

void GameSimulation::on_daily_tick()
{
    ++st_.total_days_elapsed;
    if (st_.briefing_cooldown_days > 0)
    {
        --st_.briefing_cooldown_days;
    }

    const std::int32_t dpm = std::max(1, time_cfg_.days_per_month);
    const std::int32_t mpy = std::max(1, time_cfg_.months_per_year);

    ++st_.day;
    if (st_.day > dpm)
    {
        st_.day = 1;
        on_monthly_tick();
        ++st_.month;
        if (st_.month > mpy)
        {
            st_.month = 1;
            ++st_.year;
        }
    }
}

MonthlyForecast GameSimulation::compute_monthly_forecast() const
{
    MonthlyForecast f{};
    const float base_tax = static_cast<float>(std::max(1, st_.base_tax_rate_pct));
    const float tax_ratio = static_cast<float>(st_.tax_rate_pct) / base_tax;

    // Laffer-style compliance & base shrinkage above optimum tax
    const float over_opt = static_cast<float>(std::max(0, st_.tax_rate_pct - cfg_.tax_optimum_pct));
    const float laffer = std::max(0.35f, 1.0f - cfg_.laffer_penalty_coeff * over_opt);
    const float compliance = std::clamp(
        cfg_.compliance_base + static_cast<float>(st_.stability) * cfg_.compliance_stability_weight,
        0.55f,
        1.15f);

    float bill_rev_bonus_pct = 0.0f;
    std::int32_t bill_monthly_cost = 0;
    for (std::size_t i = 0; i < st_.bill_count && i < cfg_.bill_count; ++i)
    {
        if (st_.bill_states[i] == BillStatus::Passed)
        {
            bill_rev_bonus_pct += static_cast<float>(cfg_.bills[i].revenue_pct_bonus);
            bill_monthly_cost += cfg_.bills[i].monthly_cost_units;
        }
    }

    const float rev_mult = tax_ratio * laffer * (compliance / std::max(0.1f, cfg_.compliance_base)) *
                           (1.0f + bill_rev_bonus_pct * 0.01f);
    f.revenue_units = std::max(0, round_to_i32(static_cast<float>(st_.base_revenue_units) * rev_mult));

    // Expense scales with ministry health + education share & active programs
    const float alloc_delta_pct =
        static_cast<float>((st_.health_budget_pct - 14) + (st_.education_budget_pct - 16));
    const float ministry_expense =
        static_cast<float>(st_.base_expense_units) * std::max(0.65f, 1.0f + alloc_delta_pct * 0.018f);
    const std::int32_t prog_cost =
        (st_.health_program_active ? cfg_.health_program_cost_units : 0) +
        (st_.education_program_active ? cfg_.education_program_cost_units : 0);

    f.expense_units = std::max(0, round_to_i32(ministry_expense) + prog_cost + bill_monthly_cost);
    f.net_units = f.revenue_units - f.expense_units;

    const float tax_diff = static_cast<float>(st_.tax_rate_pct - cfg_.tax_optimum_pct);
    const float health_effect =
        static_cast<float>(st_.health_budget_pct - 12) * cfg_.health_approval_weight +
        (st_.health_program_active ? cfg_.health_program_approval_gain : 0.0f);
    const float edu_effect =
        static_cast<float>(st_.education_budget_pct - 14) * cfg_.education_approval_weight +
        (st_.education_program_active ? cfg_.education_program_approval_gain : 0.0f);
    const float approval_f =
        (-tax_diff * cfg_.tax_approval_sensitivity) + health_effect + edu_effect;

    const float fiscal_stab =
        (f.net_units < 0) ? -cfg_.deficit_stability_penalty : cfg_.surplus_stability_bonus;
    const float prog_stab =
        (st_.health_program_active ? cfg_.health_program_stability_gain : 0.0f) +
        (st_.education_program_active ? cfg_.education_program_stability_gain : 0.0f);
    const float stability_f = fiscal_stab + prog_stab + (approval_f * 0.25f);

    f.projected_approval_delta = round_to_i32(approval_f);
    f.projected_stability_delta = round_to_i32(stability_f);
    return f;
}

void GameSimulation::on_monthly_tick()
{
    ++st_.total_months_elapsed;
    const MonthlyForecast f = compute_monthly_forecast();

    // Small deterministic macro noise (-1..+1 revenue units per month) from seeded RNG
    const std::int32_t macro_noise = static_cast<std::int32_t>(next_u32() % 5U) - 2;
    const std::int32_t rev = std::max(0, f.revenue_units + macro_noise);
    const std::int32_t exp = f.expense_units;
    const std::int32_t net = rev - exp;

    st_.budget_units += net;
    st_.last_monthly_revenue = rev;
    st_.last_monthly_expense = exp;
    st_.last_monthly_net = net;

    const std::int32_t prev_app = st_.approval;
    const std::int32_t prev_stab = st_.stability;

    st_.approval = std::clamp(st_.approval + f.projected_approval_delta, 0, 100);
    std::int32_t extra_crisis_stab = (st_.budget_units < 0) ? -2 : 0;
    st_.stability = std::clamp(st_.stability + f.projected_stability_delta + extra_crisis_stab, 0, 100);

    st_.last_approval_delta = st_.approval - prev_app;
    st_.last_stability_delta = st_.stability - prev_stab;
}

void GameSimulation::adjust_tax_rate(std::int32_t direction)
{
    const std::int32_t step = (direction >= 0) ? cfg_.tax_step_pct : -cfg_.tax_step_pct;
    st_.tax_rate_pct = std::clamp(st_.tax_rate_pct + step, cfg_.tax_min_pct, cfg_.tax_max_pct);
}

void GameSimulation::adjust_health_budget(std::int32_t direction)
{
    const std::int32_t step =
        (direction >= 0) ? cfg_.ministry_budget_step_pct : -cfg_.ministry_budget_step_pct;
    st_.health_budget_pct = std::clamp(
        st_.health_budget_pct + step, cfg_.ministry_budget_min_pct, cfg_.ministry_budget_max_pct);
}

void GameSimulation::toggle_health_program()
{
    st_.health_program_active = !st_.health_program_active;
}

void GameSimulation::adjust_education_budget(std::int32_t direction)
{
    const std::int32_t step =
        (direction >= 0) ? cfg_.ministry_budget_step_pct : -cfg_.ministry_budget_step_pct;
    st_.education_budget_pct = std::clamp(
        st_.education_budget_pct + step, cfg_.ministry_budget_min_pct, cfg_.ministry_budget_max_pct);
}

void GameSimulation::toggle_education_program()
{
    st_.education_program_active = !st_.education_program_active;
}

bool GameSimulation::issue_presidential_briefing()
{
    if (st_.briefing_cooldown_days > 0)
    {
        return false;
    }
    const std::int32_t prev = st_.approval;
    st_.approval = std::clamp(st_.approval + cfg_.briefing_approval_pulse, 0, 100);
    st_.last_approval_delta = st_.approval - prev;
    st_.briefing_cooldown_days = std::max(1, cfg_.briefing_cooldown_days);
    return true;
}

BillVoteResult GameSimulation::vote_on_bill(std::size_t bill_index)
{
    BillVoteResult r{};
    r.bill_index = bill_index;
    if (bill_index >= st_.bill_count || bill_index >= cfg_.bill_count ||
        st_.bill_states[bill_index] != BillStatus::Pending)
    {
        return r;
    }

    const BillDef& bill = cfg_.bills[bill_index];
    r.valid = true;
    r.total_seats = st_.parliament_total_seats;

    if (st_.budget_units < bill.upfront_cost_units)
    {
        r.insufficient_funds = true;
        st_.last_vote = r;
        return r;
    }

    const std::int32_t non_coal = std::max(0, st_.parliament_total_seats - st_.coalition_seats);
    r.coalition_total = st_.coalition_seats;
    r.center_total = non_coal / 3;
    r.opposition_total = non_coal - r.center_total;

    const float approval_factor = static_cast<float>(st_.approval - 50) * cfg_.approval_vote_weight;

    const float p_coal = std::clamp(
        cfg_.coalition_base_support * bill.coalition_affinity + approval_factor +
            next_unit_float() * cfg_.rng_jitter_amplitude,
        0.05f,
        0.98f);
    const float p_center = std::clamp(
        0.52f * ((bill.coalition_affinity + bill.opposition_affinity) * 0.5f) + approval_factor +
            next_unit_float() * cfg_.rng_jitter_amplitude,
        0.05f,
        0.95f);
    const float p_opp = std::clamp(
        cfg_.opposition_base_support + bill.opposition_affinity * 0.45f + approval_factor * 0.6f +
            next_unit_float() * cfg_.rng_jitter_amplitude,
        0.02f,
        0.90f);

    r.coalition_yes = std::clamp(round_to_i32(static_cast<float>(r.coalition_total) * p_coal), 0, r.coalition_total);
    r.center_yes = std::clamp(round_to_i32(static_cast<float>(r.center_total) * p_center), 0, r.center_total);
    r.opposition_yes = std::clamp(round_to_i32(static_cast<float>(r.opposition_total) * p_opp), 0, r.opposition_total);

    r.total_yes = r.coalition_yes + r.center_yes + r.opposition_yes;
    r.passed = (r.total_yes * 2) > r.total_seats;

    if (r.passed)
    {
        st_.bill_states[bill_index] = BillStatus::Passed;
        st_.budget_units -= bill.upfront_cost_units;
        const std::int32_t prev_app = st_.approval;
        const std::int32_t prev_stab = st_.stability;
        st_.approval = std::clamp(st_.approval + bill.approval_delta, 0, 100);
        st_.stability = std::clamp(st_.stability + bill.stability_delta + cfg_.pass_bill_stability_bonus, 0, 100);
        st_.last_approval_delta = st_.approval - prev_app;
        st_.last_stability_delta = st_.stability - prev_stab;
    }
    else
    {
        st_.bill_states[bill_index] = BillStatus::Rejected;
        const std::int32_t prev_stab = st_.stability;
        st_.stability = std::clamp(st_.stability - cfg_.reject_bill_stability_penalty, 0, 100);
        st_.last_stability_delta = st_.stability - prev_stab;
    }

    st_.last_vote = r;
    return r;
}

std::uint32_t GameSimulation::next_u32()
{
    // Deterministic SplitMix64 step -> upper 32 bits
    st_.rng_state += 0x9E3779B97F4A7C15ULL;
    std::uint64_t z = st_.rng_state;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    z = z ^ (z >> 31);
    return static_cast<std::uint32_t>(z >> 32);
}

float GameSimulation::next_unit_float()
{
    const std::uint32_t v = next_u32();
    const float u01 = static_cast<float>(v & 0x00FFFFFFU) / static_cast<float>(0x00FFFFFFU);
    return u01 * 2.0f - 1.0f;
}

} // namespace ns::sim
