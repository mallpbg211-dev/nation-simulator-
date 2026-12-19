#pragma once

#include "ns/country/country_loader.hpp"
#include "ns/world/world_types.hpp"

#include <cstddef>

namespace ns::world
{

// Parses and validates a city.json buffer.
ns::country::ValidationResult parse_and_validate_city_json(const char* json_text,
                                                           std::size_t json_len,
                                                           CityMapData& out_city);

// Loads countries/<country_id>/cities/<city_id>/city.json using read_fn.
ns::country::ValidationResult load_city_map(ns::country::AssetReadFn read_fn,
                                            void* user_ctx,
                                            const char* country_id,
                                            const char* city_id,
                                            CityMapData& out_city);

} // namespace ns::world
