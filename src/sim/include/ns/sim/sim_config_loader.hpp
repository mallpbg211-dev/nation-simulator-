#pragma once

#include "ns/country/country_loader.hpp"
#include "ns/sim/sim_types.hpp"

#include <cstddef>

namespace ns::sim
{

ns::country::ValidationResult parse_and_validate_sim_config(const char* json_text,
                                                            std::size_t json_len,
                                                            SimulationConfig& out_cfg);

ns::country::ValidationResult load_sim_config(ns::country::AssetReadFn read_fn,
                                              void* user_ctx,
                                              SimulationConfig& out_cfg);

} // namespace ns::sim
