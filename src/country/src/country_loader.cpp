#include "ns/country/country_loader.hpp"

#include <cJSON.h>

#include <cctype>
#include <cstdio>
#include <cstring>
#include <memory>
#include <new>

namespace ns::country
{

namespace
{

ValidationResult make_error(const char* msg)
{
    ValidationResult res;
    res.ok = false;
    std::snprintf(res.error, sizeof(res.error), "%s", (msg != nullptr) ? msg : "Unknown error");
    return res;
}

ValidationResult make_error_fmt(const char* prefix, const char* detail)
{
    ValidationResult res;
    res.ok = false;
    std::snprintf(res.error,
                  sizeof(res.error),
                  "%s: %s",
                  (prefix != nullptr) ? prefix : "Error",
                  (detail != nullptr) ? detail : "");
    return res;
}

ValidationResult make_ok()
{
    ValidationResult res;
    res.ok = true;
    res.error[0] = '\0';
    return res;
}

struct JsonDocGuard
{
    cJSON* root = nullptr;
    ~JsonDocGuard()
    {
        if (root != nullptr)
        {
            cJSON_Delete(root);
        }
    }
};

cJSON* parse_json_object(const char* json_bytes,
                         std::size_t json_len,
                         const char* file_label,
                         ValidationResult& err_out)
{
    if (json_bytes == nullptr || json_len == 0)
    {
        err_out = make_error_fmt(file_label, "empty JSON input");
        return nullptr;
    }

    cJSON* root = cJSON_ParseWithLength(json_bytes, json_len);
    if (root == nullptr)
    {
        const char* ptr = cJSON_GetErrorPtr();
        err_out = make_error_fmt(file_label, (ptr != nullptr) ? ptr : "invalid JSON syntax");
        return nullptr;
    }
    if (!cJSON_IsObject(root))
    {
        cJSON_Delete(root);
        err_out = make_error_fmt(file_label, "root must be a JSON object");
        return nullptr;
    }

    const cJSON* schema_item = cJSON_GetObjectItemCaseSensitive(root, "schema");
    if (!cJSON_IsNumber(schema_item))
    {
        cJSON_Delete(root);
        err_out = make_error_fmt(file_label, "missing numeric 'schema' field");
        return nullptr;
    }
    if (schema_item->valueint != kSupportedSchemaVersion ||
        static_cast<double>(schema_item->valueint) != schema_item->valuedouble)
    {
        char msg[128]{};
        std::snprintf(msg,
                      sizeof(msg),
                      "unsupported schema version %g (expected %d)",
                      schema_item->valuedouble,
                      kSupportedSchemaVersion);
        cJSON_Delete(root);
        err_out = make_error_fmt(file_label, msg);
        return nullptr;
    }

    return root;
}

bool read_required_string(const cJSON* obj,
                          const char* key,
                          char* out_buf,
                          std::size_t out_cap,
                          const char* file_label,
                          ValidationResult& err_out)
{
    const cJSON* item = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (!cJSON_IsString(item) || item->valuestring == nullptr || item->valuestring[0] == '\0')
    {
        char msg[128]{};
        std::snprintf(msg, sizeof(msg), "missing or empty string '%s'", key);
        err_out = make_error_fmt(file_label, msg);
        return false;
    }
    std::snprintf(out_buf, out_cap, "%s", item->valuestring);
    return true;
}

bool read_required_int(const cJSON* obj,
                       const char* key,
                       int min_val,
                       int max_val,
                       int& out_val,
                       const char* file_label,
                       ValidationResult& err_out)
{
    const cJSON* item = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (!cJSON_IsNumber(item))
    {
        char msg[128]{};
        std::snprintf(msg, sizeof(msg), "missing number '%s'", key);
        err_out = make_error_fmt(file_label, msg);
        return false;
    }
    const int val = item->valueint;
    if (val < min_val || val > max_val)
    {
        char msg[128]{};
        std::snprintf(
            msg, sizeof(msg), "field '%s'=%d out of range [%d..%d]", key, val, min_val, max_val);
        err_out = make_error_fmt(file_label, msg);
        return false;
    }
    out_val = val;
    return true;
}

bool read_required_float(const cJSON* obj,
                         const char* key,
                         float min_val,
                         float max_val,
                         float& out_val,
                         const char* file_label,
                         ValidationResult& err_out)
{
    const cJSON* item = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (!cJSON_IsNumber(item))
    {
        char msg[128]{};
        std::snprintf(msg, sizeof(msg), "missing number '%s'", key);
        err_out = make_error_fmt(file_label, msg);
        return false;
    }
    const float val = static_cast<float>(item->valuedouble);
    if (val < min_val || val > max_val)
    {
        char msg[128]{};
        std::snprintf(msg,
                      sizeof(msg),
                      "field '%s'=%.2f out of range [%.2f..%.2f]",
                      key,
                      static_cast<double>(val),
                      static_cast<double>(min_val),
                      static_cast<double>(max_val));
        err_out = make_error_fmt(file_label, msg);
        return false;
    }
    out_val = val;
    return true;
}

bool parse_hex_nibble(char ch, std::uint8_t& out)
{
    if (ch >= '0' && ch <= '9')
    {
        out = static_cast<std::uint8_t>(ch - '0');
        return true;
    }
    const char lo = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    if (lo >= 'a' && lo <= 'f')
    {
        out = static_cast<std::uint8_t>(10 + (lo - 'a'));
        return true;
    }
    return false;
}

bool parse_hex_color(const char* hex, RgbaColor& out_color)
{
    if (hex == nullptr || hex[0] != '#' || std::strlen(hex) != 7)
    {
        return false;
    }
    std::uint8_t nibbles[6]{};
    for (std::size_t i = 0; i < 6; ++i)
    {
        if (!parse_hex_nibble(hex[1 + i], nibbles[i]))
        {
            return false;
        }
    }
    out_color.r = static_cast<std::uint8_t>((nibbles[0] << 4) | nibbles[1]);
    out_color.g = static_cast<std::uint8_t>((nibbles[2] << 4) | nibbles[3]);
    out_color.b = static_cast<std::uint8_t>((nibbles[4] << 4) | nibbles[5]);
    out_color.a = 255;
    return true;
}

bool read_string_array(const cJSON* obj,
                       const char* key,
                       std::size_t max_entries,
                       char out_entries[][kMaxShortText],
                       std::size_t& out_count,
                       const char* file_label,
                       ValidationResult& err_out)
{
    const cJSON* arr = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (!cJSON_IsArray(arr))
    {
        char msg[128]{};
        std::snprintf(msg, sizeof(msg), "missing array '%s'", key);
        err_out = make_error_fmt(file_label, msg);
        return false;
    }
    const int size = cJSON_GetArraySize(arr);
    if (size <= 0)
    {
        char msg[128]{};
        std::snprintf(msg, sizeof(msg), "array '%s' must not be empty", key);
        err_out = make_error_fmt(file_label, msg);
        return false;
    }

    std::size_t count = 0;
    const cJSON* elem = nullptr;
    cJSON_ArrayForEach(elem, arr)
    {
        if (count >= max_entries)
        {
            break;
        }
        if (!cJSON_IsString(elem) || elem->valuestring == nullptr || elem->valuestring[0] == '\0')
        {
            char msg[128]{};
            std::snprintf(msg, sizeof(msg), "invalid string element in '%s'", key);
            err_out = make_error_fmt(file_label, msg);
            return false;
        }
        std::snprintf(out_entries[count], kMaxShortText, "%s", elem->valuestring);
        ++count;
    }
    out_count = count;
    return true;
}

void append_text(char* dst, std::size_t cap, std::size_t& pos, const char* src)
{
    if (dst == nullptr || cap == 0 || src == nullptr)
    {
        return;
    }
    for (std::size_t i = 0; src[i] != '\0' && (pos + 1) < cap; ++i)
    {
        dst[pos++] = src[i];
    }
    dst[pos] = '\0';
}

} // namespace

void generate_president_name(const CountryData& country,
                             std::uint32_t seed,
                             char* out_buf,
                             std::size_t out_cap)
{
    if (out_buf == nullptr || out_cap == 0)
    {
        return;
    }
    out_buf[0] = '\0';
    const CountryProfile& p = country.profile;
    if (p.first_name_count == 0 || p.last_name_count == 0)
    {
        std::snprintf(out_buf, out_cap, "Kepala Negara");
        return;
    }

    // Deterministic SplitMix32 mix so names vary across runs/countries without std::rand().
    std::uint32_t s = seed + 0x9E3779B9U;
    s = (s ^ (s >> 16)) * 0x85EBCA6BU;
    s = (s ^ (s >> 13)) * 0xC2B2AE35U;
    s ^= (s >> 16);

    const std::size_t first_idx = static_cast<std::size_t>(s) % p.first_name_count;
    const std::size_t last_idx = static_cast<std::size_t>(s >> 16) % p.last_name_count;
    std::snprintf(out_buf, out_cap, "%s %s", p.first_names[first_idx], p.last_names[last_idx]);
}

void format_npc_greeting(const CountryData& country,
                         const char* president_name,
                         char* out_buf,
                         std::size_t out_cap)
{
    if (out_buf == nullptr || out_cap == 0)
    {
        return;
    }
    out_buf[0] = '\0';

    const char* tpl = country.profile.npc_greeting;
    const char* title = country.profile.head_title;
    const char* pname = (president_name != nullptr) ? president_name : "";

    std::size_t pos = 0;
    for (std::size_t i = 0; tpl[i] != '\0' && (pos + 1) < out_cap;)
    {
        if (std::strncmp(&tpl[i], "{title}", 7) == 0)
        {
            append_text(out_buf, out_cap, pos, title);
            i += 7;
        }
        else if (std::strncmp(&tpl[i], "{name}", 6) == 0)
        {
            append_text(out_buf, out_cap, pos, pname);
            i += 6;
        }
        else
        {
            out_buf[pos++] = tpl[i++];
            out_buf[pos] = '\0';
        }
    }
}

ValidationResult parse_and_validate_time_config(const char* json_bytes,
                                                std::size_t json_len,
                                                TimeConfig& out_config)
{
    out_config = TimeConfig{};
    ValidationResult err;
    JsonDocGuard guard{parse_json_object(json_bytes, json_len, "time_config.json", err)};
    if (guard.root == nullptr)
    {
        return err;
    }

    out_config.schema = kSupportedSchemaVersion;
    if (!read_required_float(guard.root,
                             "real_seconds_per_game_hour",
                             0.01f,
                             3600.0f,
                             out_config.real_seconds_per_game_hour,
                             "time_config.json",
                             err) ||
        !read_required_int(
            guard.root, "days_per_month", 1, 366, out_config.days_per_month, "time_config.json", err) ||
        !read_required_int(guard.root,
                           "months_per_year",
                           1,
                           24,
                           out_config.months_per_year,
                           "time_config.json",
                           err) ||
        !read_required_string(guard.root,
                              "default_speed_id",
                              out_config.default_speed_id,
                              sizeof(out_config.default_speed_id),
                              "time_config.json",
                              err))
    {
        return err;
    }

    const cJSON* speeds_arr = cJSON_GetObjectItemCaseSensitive(guard.root, "speeds");
    if (!cJSON_IsArray(speeds_arr) || cJSON_GetArraySize(speeds_arr) <= 0)
    {
        return make_error("time_config.json: missing or empty 'speeds' array");
    }

    bool found_default = false;
    const cJSON* elem = nullptr;
    cJSON_ArrayForEach(elem, speeds_arr)
    {
        if (out_config.speed_count >= kMaxTimeSpeeds)
        {
            break;
        }
        if (!cJSON_IsObject(elem))
        {
            return make_error("time_config.json: speed entry must be an object");
        }
        TimeSpeedOption opt{};
        if (!read_required_string(
                elem, "id", opt.id, sizeof(opt.id), "time_config.json[speeds]", err) ||
            !read_required_string(
                elem, "label", opt.label, sizeof(opt.label), "time_config.json[speeds]", err) ||
            !read_required_float(
                elem, "multiplier", 0.0f, 100.0f, opt.multiplier, "time_config.json[speeds]", err))
        {
            return err;
        }
        if (std::strcmp(opt.id, out_config.default_speed_id) == 0)
        {
            out_config.default_speed_index = out_config.speed_count;
            found_default = true;
        }
        out_config.speeds[out_config.speed_count++] = opt;
    }

    if (!found_default)
    {
        return make_error("time_config.json: default_speed_id not found in speeds array");
    }
    return make_ok();
}

ValidationResult parse_and_validate_country_index(const char* json_bytes,
                                                  std::size_t json_len,
                                                  char out_ids[kMaxCountries][8],
                                                  std::size_t& out_count)
{
    out_count = 0;
    ValidationResult err;
    JsonDocGuard guard{parse_json_object(json_bytes, json_len, "countries/index.json", err)};
    if (guard.root == nullptr)
    {
        return err;
    }

    const cJSON* arr = cJSON_GetObjectItemCaseSensitive(guard.root, "countries");
    if (!cJSON_IsArray(arr) || cJSON_GetArraySize(arr) <= 0)
    {
        return make_error("countries/index.json: missing or empty 'countries' array");
    }

    const cJSON* elem = nullptr;
    cJSON_ArrayForEach(elem, arr)
    {
        if (out_count >= kMaxCountries)
        {
            break;
        }
        if (!cJSON_IsString(elem) || elem->valuestring == nullptr || elem->valuestring[0] == '\0')
        {
            return make_error("countries/index.json: invalid country id entry");
        }
        std::snprintf(out_ids[out_count], 8, "%s", elem->valuestring);
        ++out_count;
    }
    return make_ok();
}

ValidationResult parse_and_validate_country_bundle(const char* expected_id,
                                                   const CountryJsonBuffers& buffers,
                                                   CountryData& out_country)
{
    out_country = CountryData{};
    ValidationResult err;

    // 1. profile.json
    JsonDocGuard prof_guard{
        parse_json_object(buffers.profile_json, buffers.profile_len, "profile.json", err)};
    if (prof_guard.root == nullptr)
    {
        return err;
    }

    CountryProfile& p = out_country.profile;
    if (!read_required_string(prof_guard.root, "id", p.id, sizeof(p.id), "profile.json", err) ||
        !read_required_string(
            prof_guard.root, "name", p.name, sizeof(p.name), "profile.json", err) ||
        !read_required_string(
            prof_guard.root, "capital", p.capital, sizeof(p.capital), "profile.json", err) ||
        !read_required_string(prof_guard.root,
                              "government_type",
                              p.government_type,
                              sizeof(p.government_type),
                              "profile.json",
                              err) ||
        !read_required_string(prof_guard.root,
                              "government_label",
                              p.government_label,
                              sizeof(p.government_label),
                              "profile.json",
                              err) ||
        !read_required_string(
            prof_guard.root, "head_title", p.head_title, sizeof(p.head_title), "profile.json", err) ||
        !read_required_string(prof_guard.root,
                              "npc_greeting",
                              p.npc_greeting,
                              sizeof(p.npc_greeting),
                              "profile.json",
                              err) ||
        !read_required_string(prof_guard.root,
                              "currency_code",
                              p.currency_code,
                              sizeof(p.currency_code),
                              "profile.json",
                              err) ||
        !read_required_string(
            prof_guard.root, "difficulty", p.difficulty, sizeof(p.difficulty), "profile.json", err))
    {
        return err;
    }

    if (expected_id != nullptr && expected_id[0] != '\0' && std::strcmp(p.id, expected_id) != 0)
    {
        return make_error_fmt("profile.json", "id mismatch with countries/index.json");
    }

    const cJSON* flags_arr = cJSON_GetObjectItemCaseSensitive(prof_guard.root, "flag_colors");
    if (!cJSON_IsArray(flags_arr) || cJSON_GetArraySize(flags_arr) <= 0)
    {
        return make_error("profile.json: missing or empty 'flag_colors' array");
    }
    const cJSON* fitem = nullptr;
    cJSON_ArrayForEach(fitem, flags_arr)
    {
        if (p.flag_color_count >= kMaxFlagColors)
        {
            break;
        }
        RgbaColor col{};
        if (!cJSON_IsString(fitem) || !parse_hex_color(fitem->valuestring, col))
        {
            return make_error("profile.json: invalid hex color in 'flag_colors' (expected #RRGGBB)");
        }
        p.flag_colors[p.flag_color_count++] = col;
    }

    if (!read_string_array(prof_guard.root,
                           "president_first_names",
                           kMaxNamePoolEntries,
                           p.first_names,
                           p.first_name_count,
                           "profile.json",
                           err) ||
        !read_string_array(prof_guard.root,
                           "president_last_names",
                           kMaxNamePoolEntries,
                           p.last_names,
                           p.last_name_count,
                           "profile.json",
                           err))
    {
        return err;
    }

    // 2. economy.json
    JsonDocGuard econ_guard{
        parse_json_object(buffers.economy_json, buffers.economy_len, "economy.json", err)};
    if (econ_guard.root == nullptr)
    {
        return err;
    }

    const cJSON* bal_flag = cJSON_GetObjectItemCaseSensitive(econ_guard.root, "is_game_balance_only");
    if (!cJSON_IsBool(bal_flag) || !cJSON_IsTrue(bal_flag))
    {
        return make_error("economy.json: 'is_game_balance_only' must be true");
    }

    CountryEconomyStarter& e = out_country.economy;
    e.is_game_balance_only = true;
    if (!read_required_string(econ_guard.root,
                              "balance_note",
                              e.balance_note,
                              sizeof(e.balance_note),
                              "economy.json",
                              err) ||
        !read_required_int(econ_guard.root,
                           "starting_budget_units",
                           0,
                           1000000,
                           e.starting_budget_units,
                           "economy.json",
                           err) ||
        !read_required_int(econ_guard.root,
                           "monthly_revenue_units",
                           0,
                           1000000,
                           e.monthly_revenue_units,
                           "economy.json",
                           err) ||
        !read_required_int(econ_guard.root,
                           "monthly_expense_units",
                           0,
                           1000000,
                           e.monthly_expense_units,
                           "economy.json",
                           err) ||
        !read_required_int(econ_guard.root, "gdp_index", 1, 10000, e.gdp_index, "economy.json", err) ||
        !read_required_int(
            econ_guard.root, "tax_rate_pct", 0, 100, e.tax_rate_pct, "economy.json", err) ||
        !read_required_int(econ_guard.root,
                           "health_budget_pct",
                           0,
                           100,
                           e.health_budget_pct,
                           "economy.json",
                           err) ||
        !read_required_int(econ_guard.root,
                           "education_budget_pct",
                           0,
                           100,
                           e.education_budget_pct,
                           "economy.json",
                           err))
    {
        return err;
    }

    // 3. government.json
    JsonDocGuard gov_guard{
        parse_json_object(buffers.government_json, buffers.government_len, "government.json", err)};
    if (gov_guard.root == nullptr)
    {
        return err;
    }

    CountryGovernmentStarter& g = out_country.government;
    if (!read_required_int(
            gov_guard.root, "approval_initial", 0, 100, g.approval_initial, "government.json", err) ||
        !read_required_int(gov_guard.root,
                           "stability_initial",
                           0,
                           100,
                           g.stability_initial,
                           "government.json",
                           err) ||
        !read_required_int(gov_guard.root,
                           "parliament_total_seats",
                           1,
                           2000,
                           g.parliament_total_seats,
                           "government.json",
                           err) ||
        !read_required_int(gov_guard.root,
                           "governing_coalition_seats",
                           0,
                           g.parliament_total_seats,
                           g.governing_coalition_seats,
                           "government.json",
                           err) ||
        !read_string_array(gov_guard.root,
                           "ministries",
                           kMaxMinistries,
                           g.ministries,
                           g.ministry_count,
                           "government.json",
                           err))
    {
        return err;
    }

    // 4. tiers.json
    JsonDocGuard tier_guard{
        parse_json_object(buffers.tiers_json, buffers.tiers_len, "tiers.json", err)};
    if (tier_guard.root == nullptr)
    {
        return err;
    }

    CountryTierInfo& t = out_country.tier_info;
    if (!read_required_string(tier_guard.root, "tier", t.tier, sizeof(t.tier), "tiers.json", err) ||
        !read_required_string(tier_guard.root,
                              "default_city_id",
                              t.default_city_id,
                              sizeof(t.default_city_id),
                              "tiers.json",
                              err))
    {
        return err;
    }
    if (std::strcmp(t.tier, "A") != 0 && std::strcmp(t.tier, "B") != 0 &&
        std::strcmp(t.tier, "C") != 0)
    {
        return make_error("tiers.json: 'tier' must be A, B, or C");
    }

    return make_ok();
}

ValidationResult load_country_catalog(AssetReadFn read_fn,
                                      void* user_ctx,
                                      CountryCatalog& out_catalog)
{
    out_catalog = CountryCatalog{};
    if (read_fn == nullptr)
    {
        return make_error("load_country_catalog: read_fn is null");
    }

    struct CatalogScratch
    {
        char main_buf[kMaxJsonBufferBytes]{};
        char prof_buf[kMaxJsonBufferBytes]{};
        char econ_buf[kMaxJsonBufferBytes]{};
        char gov_buf[kMaxJsonBufferBytes]{};
        char tier_buf[kMaxJsonBufferBytes]{};
    };
    std::unique_ptr<CatalogScratch> scratch(new (std::nothrow) CatalogScratch());
    if (!scratch)
    {
        return make_error("load_country_catalog: out of memory");
    }

    std::size_t len_main = 0;
    if (!read_fn("time_config.json",
                 scratch->main_buf,
                 sizeof(scratch->main_buf),
                 len_main,
                 user_ctx))
    {
        return make_error("failed to read data/time_config.json");
    }
    ValidationResult res = parse_and_validate_time_config(
        scratch->main_buf, len_main, out_catalog.time_config);
    if (!res.ok)
    {
        return res;
    }

    if (!read_fn("countries/index.json",
                 scratch->main_buf,
                 sizeof(scratch->main_buf),
                 len_main,
                 user_ctx))
    {
        return make_error("failed to read data/countries/index.json");
    }
    char ids[kMaxCountries][8]{};
    std::size_t id_count = 0;
    res = parse_and_validate_country_index(scratch->main_buf, len_main, ids, id_count);
    if (!res.ok)
    {
        return res;
    }

    for (std::size_t i = 0; i < id_count; ++i)
    {
        char path[128]{};
        std::size_t prof_len = 0;
        std::size_t econ_len = 0;
        std::size_t gov_len = 0;
        std::size_t tier_len = 0;

        std::snprintf(path, sizeof(path), "countries/%s/profile.json", ids[i]);
        if (!read_fn(path, scratch->prof_buf, sizeof(scratch->prof_buf), prof_len, user_ctx))
        {
            return make_error_fmt("failed to read", path);
        }
        std::snprintf(path, sizeof(path), "countries/%s/economy.json", ids[i]);
        if (!read_fn(path, scratch->econ_buf, sizeof(scratch->econ_buf), econ_len, user_ctx))
        {
            return make_error_fmt("failed to read", path);
        }
        std::snprintf(path, sizeof(path), "countries/%s/government.json", ids[i]);
        if (!read_fn(path, scratch->gov_buf, sizeof(scratch->gov_buf), gov_len, user_ctx))
        {
            return make_error_fmt("failed to read", path);
        }
        std::snprintf(path, sizeof(path), "countries/%s/tiers.json", ids[i]);
        if (!read_fn(path, scratch->tier_buf, sizeof(scratch->tier_buf), tier_len, user_ctx))
        {
            return make_error_fmt("failed to read", path);
        }

        CountryJsonBuffers bundles{};
        bundles.profile_json = scratch->prof_buf;
        bundles.profile_len = prof_len;
        bundles.economy_json = scratch->econ_buf;
        bundles.economy_len = econ_len;
        bundles.government_json = scratch->gov_buf;
        bundles.government_len = gov_len;
        bundles.tiers_json = scratch->tier_buf;
        bundles.tiers_len = tier_len;

        CountryData cdata{};
        res = parse_and_validate_country_bundle(ids[i], bundles, cdata);
        if (!res.ok)
        {
            char err_ctx[kMaxErrorBytes]{};
            std::snprintf(err_ctx, sizeof(err_ctx), "[%.7s] %.240s", ids[i], res.error);
            return make_error(err_ctx);
        }
        out_catalog.countries[out_catalog.country_count++] = cdata;
    }

    return make_ok();
}

bool posix_read_asset(const char* data_root,
                      const char* relative_path,
                      char* out_buf,
                      std::size_t out_cap,
                      std::size_t& out_len)
{
    out_len = 0;
    if (data_root == nullptr || relative_path == nullptr || out_buf == nullptr || out_cap < 2)
    {
        return false;
    }
    char full_path[512]{};
    std::snprintf(full_path, sizeof(full_path), "%s/%s", data_root, relative_path);
    std::FILE* f = std::fopen(full_path, "rb");
    if (f == nullptr)
    {
        return false;
    }
    const std::size_t n = std::fread(out_buf, 1, out_cap - 1, f);
    const bool eof_ok = (std::feof(f) != 0 || n < (out_cap - 1));
    std::fclose(f);
    if (!eof_ok && n == (out_cap - 1))
    {
        return false;
    }
    out_buf[n] = '\0';
    out_len = n;
    return true;
}

} // namespace ns::country
