#pragma once

#include "ns/country/country_types.hpp"
#include "ns/sim/sim_types.hpp"

namespace ns::sim
{

constexpr float kFixedSimStepSec = 1.0f / 30.0f;

class GameSimulation
{
public:
    void initialize(const SimulationConfig& cfg,
                    const ns::country::TimeConfig& time_cfg,
                    const ns::country::CountryData& country);

    void restore_state(const SimulationConfig& cfg,
                       const ns::country::TimeConfig& time_cfg,
                       const SimRuntimeState& saved);

    // Advances simulation using fixed 1/30 s step; returns true if a monthly tick fired.
    bool advance_frame(float raw_dt_sec, float speed_multiplier);

    // Ministry & Landmark decisions
    void adjust_tax_rate(std::int32_t direction);
    void adjust_health_budget(std::int32_t direction);
    void toggle_health_program();
    void adjust_education_budget(std::int32_t direction);
    void toggle_education_program();
    bool issue_presidential_briefing();
    BillVoteResult vote_on_bill(std::size_t bill_index);

    MonthlyForecast compute_monthly_forecast() const;

    const SimulationConfig& config() const { return cfg_; }
    const SimRuntimeState& state() const { return st_; }
    SimRuntimeState& mutable_state() { return st_; }

private:
    void step_fixed(float speed_multiplier);
    void on_daily_tick();
    void on_monthly_tick();
    std::uint32_t next_u32();
    float next_unit_float(); // [-1.0, +1.0]

    SimulationConfig cfg_{};
    ns::country::TimeConfig time_cfg_{};
    SimRuntimeState st_{};
};

} // namespace ns::sim
