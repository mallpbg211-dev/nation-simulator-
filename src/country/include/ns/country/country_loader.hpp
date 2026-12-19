#pragma once

#include "ns/country/country_types.hpp"

#include <cstddef>

namespace ns::country
{

constexpr std::size_t kMaxJsonBufferBytes = 16384;
constexpr std::size_t kMaxErrorBytes = 256;

// Callback reads a relative asset path under the data root (for example "time_config.json"
// or "countries/index.json") into `out_buf` (null-terminated by caller or loader).
using AssetReadFn = bool (*)(const char* relative_path,
                             char* out_buf,
                             std::size_t out_cap,
                             std::size_t& out_len,
                             void* user_ctx);

struct CountryJsonBuffers
{
    const char* profile_json = nullptr;
    std::size_t profile_len = 0;
    const char* economy_json = nullptr;
    std::size_t economy_len = 0;
    const char* government_json = nullptr;
    std::size_t government_len = 0;
    const char* tiers_json = nullptr;
    std::size_t tiers_len = 0;
};

struct ValidationResult
{
    bool ok = false;
    char error[kMaxErrorBytes]{};
};

ValidationResult parse_and_validate_time_config(const char* json_bytes,
                                                std::size_t json_len,
                                                TimeConfig& out_config);

ValidationResult parse_and_validate_country_index(const char* json_bytes,
                                                  std::size_t json_len,
                                                  char out_ids[kMaxCountries][8],
                                                  std::size_t& out_count);

ValidationResult parse_and_validate_country_bundle(const char* expected_id,
                                                   const CountryJsonBuffers& buffers,
                                                   CountryData& out_country);

ValidationResult load_country_catalog(AssetReadFn read_fn,
                                      void* user_ctx,
                                      CountryCatalog& out_catalog);

// Host/POSIX convenience reader rooted at `data_root` (e.g. "assets/data").
bool posix_read_asset(const char* data_root,
                      const char* relative_path,
                      char* out_buf,
                      std::size_t out_cap,
                      std::size_t& out_len);

} // namespace ns::country
