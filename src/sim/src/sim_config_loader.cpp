#include "ns/sim/sim_config_loader.hpp"

#include <cJSON.h>

#include <cstdio>
#include <cstring>
#include <memory>
#include <new>

namespace ns::sim
{

namespace
{

constexpr int kExpectedSchema = 1;
constexpr std::size_t kSimJsonCap = 16U * 1024U;

ns::country::ValidationResult make_ok()
{
    ns::country::ValidationResult r{};
    r.ok = true;
    return r;
}

ns::country::ValidationResult make_err(const char* msg)
{
    ns::country::ValidationResult r{};
    r.ok = false;
    std::snprintf(r.error, sizeof(r.error), "%s", (msg != nullptr) ? msg : "unknown error");
    return r;
}

bool copy_req_str(const cJSON* obj, const char* key, char* dst, std::size_t cap)
{
    const cJSON* item = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (!cJSON_IsString(item) || item->valuestring == nullptr || item->valuestring[0] == '\0')
    {
        return false;
    }
    const std::size_t len = std::strlen(item->valuestring);
    if (len >= cap) return false;
    std::memcpy(dst, item->valuestring, len + 1U);
    return true;
}

bool get_req_int(const cJSON* obj, const char* key, std::int32_t& out)
{
    const cJSON* item = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (!cJSON_IsNumber(item)) return false;
    out = static_cast<std::int32_t>(item->valueint);
    return true;
}

bool get_req_float(const cJSON* obj, const char* key, float& out)
{
    const cJSON* item = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (!cJSON_IsNumber(item)) return false;
    out = static_cast<float>(item->valuedouble);
    return true;
}

struct JsonGuard
{
    cJSON* root = nullptr;
    ~JsonGuard() { cJSON_Delete(root); }
};

} // namespace

ns::country::ValidationResult parse_and_validate_sim_config(const char* json_text,
                                                            std::size_t json_len,
                                                            SimulationConfig& out_cfg)
{
    out_cfg = SimulationConfig{};
    if (json_text == nullptr || json_len == 0)
    {
        return make_err("simulation_config.json is empty");
    }
    JsonGuard doc{cJSON_ParseWithLength(json_text, json_len)};
    if (doc.root == nullptr || !cJSON_IsObject(doc.root))
    {
        return make_err("simulation_config.json invalid JSON root");
    }

    const cJSON* schema_item = cJSON_GetObjectItemCaseSensitive(doc.root, "schema");
    if (!cJSON_IsNumber(schema_item) || schema_item->valueint != kExpectedSchema)
    {
        return make_err("simulation_config.json unsupported schema");
    }
    out_cfg.schema = schema_item->valueint;

    const cJSON* gb_item = cJSON_GetObjectItemCaseSensitive(doc.root, "is_game_balance_only");
    if (!cJSON_IsBool(gb_item) || !cJSON_IsTrue(gb_item))
    {
        return make_err("simulation_config.json must set is_game_balance_only=true");
    }
    out_cfg.is_game_balance_only = true;

    const cJSON* seed_item = cJSON_GetObjectItemCaseSensitive(doc.root, "initial_seed");
    if (!cJSON_IsNumber(seed_item) || seed_item->valuedouble < 1.0)
    {
        return make_err("simulation_config.json invalid initial_seed");
    }
    out_cfg.initial_seed = static_cast<std::uint32_t>(seed_item->valuedouble);

    if (!get_req_int(doc.root, "start_year", out_cfg.start_year) ||
        !get_req_int(doc.root, "start_month", out_cfg.start_month) ||
        !get_req_int(doc.root, "start_day", out_cfg.start_day) ||
        !get_req_int(doc.root, "tax_min_pct", out_cfg.tax_min_pct) ||
        !get_req_int(doc.root, "tax_max_pct", out_cfg.tax_max_pct) ||
        !get_req_int(doc.root, "tax_step_pct", out_cfg.tax_step_pct) ||
        !get_req_int(doc.root, "tax_optimum_pct", out_cfg.tax_optimum_pct) ||
        !get_req_float(doc.root, "laffer_penalty_coeff", out_cfg.laffer_penalty_coeff) ||
        !get_req_float(doc.root, "compliance_base", out_cfg.compliance_base) ||
        !get_req_float(doc.root, "compliance_stability_weight", out_cfg.compliance_stability_weight) ||
        !get_req_int(doc.root, "ministry_budget_min_pct", out_cfg.ministry_budget_min_pct) ||
        !get_req_int(doc.root, "ministry_budget_max_pct", out_cfg.ministry_budget_max_pct) ||
        !get_req_int(doc.root, "ministry_budget_step_pct", out_cfg.ministry_budget_step_pct) ||
        !copy_req_str(doc.root, "health_program_name", out_cfg.health_program_name, sizeof(out_cfg.health_program_name)) ||
        !get_req_int(doc.root, "health_program_cost_units", out_cfg.health_program_cost_units) ||
        !get_req_float(doc.root, "health_program_approval_gain", out_cfg.health_program_approval_gain) ||
        !get_req_float(doc.root, "health_program_stability_gain", out_cfg.health_program_stability_gain) ||
        !copy_req_str(doc.root, "education_program_name", out_cfg.education_program_name, sizeof(out_cfg.education_program_name)) ||
        !get_req_int(doc.root, "education_program_cost_units", out_cfg.education_program_cost_units) ||
        !get_req_float(doc.root, "education_program_approval_gain", out_cfg.education_program_approval_gain) ||
        !get_req_float(doc.root, "education_program_stability_gain", out_cfg.education_program_stability_gain) ||
        !get_req_float(doc.root, "tax_approval_sensitivity", out_cfg.tax_approval_sensitivity) ||
        !get_req_float(doc.root, "health_approval_weight", out_cfg.health_approval_weight) ||
        !get_req_float(doc.root, "education_approval_weight", out_cfg.education_approval_weight) ||
        !get_req_float(doc.root, "deficit_stability_penalty", out_cfg.deficit_stability_penalty) ||
        !get_req_float(doc.root, "surplus_stability_bonus", out_cfg.surplus_stability_bonus) ||
        !get_req_int(doc.root, "briefing_approval_pulse", out_cfg.briefing_approval_pulse) ||
        !get_req_int(doc.root, "briefing_cooldown_days", out_cfg.briefing_cooldown_days) ||
        !get_req_float(doc.root, "coalition_base_support", out_cfg.coalition_base_support) ||
        !get_req_float(doc.root, "opposition_base_support", out_cfg.opposition_base_support) ||
        !get_req_float(doc.root, "approval_vote_weight", out_cfg.approval_vote_weight) ||
        !get_req_float(doc.root, "rng_jitter_amplitude", out_cfg.rng_jitter_amplitude) ||
        !get_req_int(doc.root, "pass_bill_stability_bonus", out_cfg.pass_bill_stability_bonus) ||
        !get_req_int(doc.root, "reject_bill_stability_penalty", out_cfg.reject_bill_stability_penalty))
    {
        return make_err("simulation_config.json missing/invalid coefficient fields");
    }

    if (out_cfg.tax_min_pct >= out_cfg.tax_max_pct || out_cfg.tax_step_pct <= 0)
    {
        return make_err("simulation_config.json invalid tax bounds");
    }

    const cJSON* bills = cJSON_GetObjectItemCaseSensitive(doc.root, "bills");
    if (!cJSON_IsArray(bills))
    {
        return make_err("simulation_config.json missing bills array");
    }
    const std::size_t count = static_cast<std::size_t>(cJSON_GetArraySize(bills));
    if (count == 0 || count > kMaxBills)
    {
        return make_err("simulation_config.json invalid bills count");
    }

    for (std::size_t i = 0; i < count; ++i)
    {
        const cJSON* item = cJSON_GetArrayItem(bills, static_cast<int>(i));
        if (!cJSON_IsObject(item)) return make_err("simulation_config.json invalid bill object");
        BillDef b{};
        if (!copy_req_str(item, "id", b.id, sizeof(b.id)) ||
            !copy_req_str(item, "title", b.title, sizeof(b.title)) ||
            !copy_req_str(item, "summary", b.summary, sizeof(b.summary)) ||
            !get_req_int(item, "upfront_cost_units", b.upfront_cost_units) ||
            !get_req_int(item, "monthly_cost_units", b.monthly_cost_units) ||
            !get_req_int(item, "approval_delta", b.approval_delta) ||
            !get_req_int(item, "stability_delta", b.stability_delta) ||
            !get_req_int(item, "revenue_pct_bonus", b.revenue_pct_bonus) ||
            !get_req_float(item, "coalition_affinity", b.coalition_affinity) ||
            !get_req_float(item, "opposition_affinity", b.opposition_affinity))
        {
            return make_err("simulation_config.json invalid bill fields");
        }
        out_cfg.bills[out_cfg.bill_count++] = b;
    }

    return make_ok();
}

ns::country::ValidationResult load_sim_config(ns::country::AssetReadFn read_fn,
                                              void* user_ctx,
                                              SimulationConfig& out_cfg)
{
    out_cfg = SimulationConfig{};
    if (read_fn == nullptr) return make_err("load_sim_config: read_fn is null");

    struct Scratch { char buf[kSimJsonCap]{}; };
    std::unique_ptr<Scratch> scratch(new (std::nothrow) Scratch());
    if (!scratch) return make_err("load_sim_config: out of memory");

    std::size_t len = 0;
    if (!read_fn("simulation_config.json", scratch->buf, sizeof(scratch->buf), len, user_ctx))
    {
        return make_err("failed to read data/simulation_config.json");
    }
    return parse_and_validate_sim_config(scratch->buf, len, out_cfg);
}

} // namespace ns::sim
