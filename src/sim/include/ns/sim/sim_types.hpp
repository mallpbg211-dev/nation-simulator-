#pragma once

#include "ns/country/country_types.hpp"

#include <cstddef>
#include <cstdint>

namespace ns::sim
{

constexpr std::size_t kMaxBills = 6;

enum class BillStatus : std::uint8_t
{
    Pending = 0,
    Passed = 1,
    Rejected = 2,
};

struct BillDef
{
    char id[32]{};
    char title[48]{};
    char summary[96]{};
    std::int32_t upfront_cost_units = 0;
    std::int32_t monthly_cost_units = 0;
    std::int32_t approval_delta = 0;
    std::int32_t stability_delta = 0;
    std::int32_t revenue_pct_bonus = 0;
    float coalition_affinity = 0.8f;
    float opposition_affinity = 0.3f;
};

struct SimulationConfig
{
    int schema = 0;
    bool is_game_balance_only = false;
    std::uint32_t initial_seed = 20261219U;
    std::int32_t start_year = 2026;
    std::int32_t start_month = 1;
    std::int32_t start_day = 1;

    std::int32_t tax_min_pct = 6;
    std::int32_t tax_max_pct = 38;
    std::int32_t tax_step_pct = 2;
    std::int32_t tax_optimum_pct = 18;
    float laffer_penalty_coeff = 0.032f;
    float compliance_base = 0.88f;
    float compliance_stability_weight = 0.0014f;

    std::int32_t ministry_budget_min_pct = 6;
    std::int32_t ministry_budget_max_pct = 36;
    std::int32_t ministry_budget_step_pct = 2;

    char health_program_name[48]{};
    std::int32_t health_program_cost_units = 70;
    float health_program_approval_gain = 1.4f;
    float health_program_stability_gain = 0.9f;

    char education_program_name[48]{};
    std::int32_t education_program_cost_units = 65;
    float education_program_approval_gain = 1.1f;
    float education_program_stability_gain = 1.2f;

    float tax_approval_sensitivity = 0.28f;
    float health_approval_weight = 0.12f;
    float education_approval_weight = 0.11f;
    float deficit_stability_penalty = 1.4f;
    float surplus_stability_bonus = 0.5f;
    std::int32_t briefing_approval_pulse = 1;
    std::int32_t briefing_cooldown_days = 15;

    float coalition_base_support = 0.84f;
    float opposition_base_support = 0.22f;
    float approval_vote_weight = 0.004f;
    float rng_jitter_amplitude = 0.10f;
    std::int32_t pass_bill_stability_bonus = 2;
    std::int32_t reject_bill_stability_penalty = 1;

    BillDef bills[kMaxBills]{};
    std::size_t bill_count = 0;
};

struct MonthlyForecast
{
    std::int32_t revenue_units = 0;
    std::int32_t expense_units = 0;
    std::int32_t net_units = 0;
    std::int32_t projected_approval_delta = 0;
    std::int32_t projected_stability_delta = 0;
};

struct BillVoteResult
{
    bool valid = false;
    bool insufficient_funds = false;
    bool passed = false;
    std::size_t bill_index = 0;
    std::int32_t coalition_yes = 0;
    std::int32_t coalition_total = 0;
    std::int32_t center_yes = 0;
    std::int32_t center_total = 0;
    std::int32_t opposition_yes = 0;
    std::int32_t opposition_total = 0;
    std::int32_t total_yes = 0;
    std::int32_t total_seats = 0;
};

struct SimRuntimeState
{
    std::uint64_t rng_state = 1ULL;
    std::int32_t year = 2026;
    std::int32_t month = 1;
    std::int32_t day = 1;
    std::int32_t hour = 8;
    float hour_progress = 0.0f;
    float fixed_accum_sec = 0.0f;
    float play_time_sec = 0.0f;
    std::uint32_t total_days_elapsed = 0;
    std::uint32_t total_months_elapsed = 0;

    std::int32_t budget_units = 0;
    std::int32_t base_revenue_units = 0;
    std::int32_t base_expense_units = 0;
    std::int32_t base_tax_rate_pct = 18;
    std::int32_t tax_rate_pct = 18;
    std::int32_t health_budget_pct = 14;
    std::int32_t education_budget_pct = 16;

    std::int32_t approval = 50;
    std::int32_t stability = 50;
    std::int32_t parliament_total_seats = 100;
    std::int32_t coalition_seats = 54;

    bool health_program_active = false;
    bool education_program_active = false;
    std::int32_t briefing_cooldown_days = 0;

    BillStatus bill_states[kMaxBills]{};
    std::size_t bill_count = 0;

    std::int32_t last_monthly_revenue = 0;
    std::int32_t last_monthly_expense = 0;
    std::int32_t last_monthly_net = 0;
    std::int32_t last_approval_delta = 0;
    std::int32_t last_stability_delta = 0;

    BillVoteResult last_vote{};
};

} // namespace ns::sim
