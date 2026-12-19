#include "ns/world/city_loader.hpp"

#include <cJSON.h>

#include <cctype>
#include <cstdio>
#include <cstring>
#include <memory>
#include <new>

namespace ns::world
{

namespace
{

constexpr int kExpectedSchema = 1;
constexpr std::size_t kCityJsonCap = 32U * 1024U;

ns::country::ValidationResult make_ok()
{
    ns::country::ValidationResult r{};
    r.ok = true;
    r.error[0] = '\0';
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
    if (len >= cap)
    {
        return false;
    }
    std::memcpy(dst, item->valuestring, len + 1U);
    return true;
}

bool get_req_float(const cJSON* obj, const char* key, float& out)
{
    const cJSON* item = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (!cJSON_IsNumber(item))
    {
        return false;
    }
    out = static_cast<float>(item->valuedouble);
    return true;
}

bool parse_hex_color(const char* str, ns::country::RgbaColor& out)
{
    if (str == nullptr || str[0] != '#' || std::strlen(str) != 7U)
    {
        return false;
    }
    auto hex_val = [](char ch) -> int {
        if (ch >= '0' && ch <= '9') return ch - '0';
        if (ch >= 'a' && ch <= 'f') return 10 + (ch - 'a');
        if (ch >= 'A' && ch <= 'F') return 10 + (ch - 'A');
        return -1;
    };
    int vals[6]{};
    for (int i = 0; i < 6; ++i)
    {
        vals[i] = hex_val(str[i + 1]);
        if (vals[i] < 0) return false;
    }
    out.r = static_cast<std::uint8_t>((vals[0] << 4) | vals[1]);
    out.g = static_cast<std::uint8_t>((vals[2] << 4) | vals[3]);
    out.b = static_cast<std::uint8_t>((vals[4] << 4) | vals[5]);
    out.a = 255U;
    return true;
}

bool get_req_color(const cJSON* obj, const char* key, ns::country::RgbaColor& out)
{
    const cJSON* item = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (!cJSON_IsString(item) || item->valuestring == nullptr)
    {
        return false;
    }
    return parse_hex_color(item->valuestring, out);
}

bool parse_landmark_kind(const char* str, LandmarkKind& out)
{
    if (str == nullptr) return false;
    if (std::strcmp(str, "palace") == 0) { out = LandmarkKind::Palace; return true; }
    if (std::strcmp(str, "parliament") == 0) { out = LandmarkKind::Parliament; return true; }
    if (std::strcmp(str, "finance") == 0) { out = LandmarkKind::FinanceMinistry; return true; }
    if (std::strcmp(str, "health") == 0) { out = LandmarkKind::HealthMinistry; return true; }
    if (std::strcmp(str, "education") == 0) { out = LandmarkKind::EducationMinistry; return true; }
    return false;
}

struct JsonGuard
{
    cJSON* root = nullptr;
    ~JsonGuard() { cJSON_Delete(root); }
};

void reset_city_defaults(CityMapData& city)
{
    city.schema = 0;
    city.city_id[0] = '\0';
    city.city_name[0] = '\0';
    city.half_extent_m = 58.0f;
    city.ground_color = ns::country::RgbaColor{78, 106, 77, 255};
    city.sky_color = ns::country::RgbaColor{107, 164, 217, 255};
    city.fog_color = ns::country::RgbaColor{184, 207, 224, 255};
    city.fog_start = 48.0f;
    city.fog_end = 105.0f;
    city.player_spawn = ns::core::Vec3{0.0f, 0.0f, -20.5f};
    city.player_spawn_yaw_deg = 180.0f;
    city.road_count = 0;
    city.sidewalk_count = 0;
    city.building_count = 0;
    city.landmark_count = 0;
    city.npc_count = 0;
}

} // namespace

ns::country::ValidationResult parse_and_validate_city_json(const char* json_text,
                                                           std::size_t json_len,
                                                           CityMapData& out_city)
{
    reset_city_defaults(out_city);
    if (json_text == nullptr || json_len == 0)
    {
        return make_err("city.json is empty");
    }
    JsonGuard doc{cJSON_ParseWithLength(json_text, json_len)};
    if (doc.root == nullptr || !cJSON_IsObject(doc.root))
    {
        return make_err("city.json invalid JSON root");
    }

    const cJSON* schema_item = cJSON_GetObjectItemCaseSensitive(doc.root, "schema");
    if (!cJSON_IsNumber(schema_item) || schema_item->valueint != kExpectedSchema)
    {
        return make_err("city.json unsupported schema version");
    }
    out_city.schema = schema_item->valueint;

    if (!copy_req_str(doc.root, "city_id", out_city.city_id, sizeof(out_city.city_id)) ||
        !copy_req_str(doc.root, "city_name", out_city.city_name, sizeof(out_city.city_name)))
    {
        return make_err("city.json missing city_id or city_name");
    }

    if (!get_req_float(doc.root, "half_extent_m", out_city.half_extent_m) ||
        out_city.half_extent_m < 20.0f || out_city.half_extent_m > 500.0f)
    {
        return make_err("city.json invalid half_extent_m");
    }

    if (!get_req_color(doc.root, "ground_color", out_city.ground_color) ||
        !get_req_color(doc.root, "sky_color", out_city.sky_color) ||
        !get_req_color(doc.root, "fog_color", out_city.fog_color) ||
        !get_req_float(doc.root, "fog_start", out_city.fog_start) ||
        !get_req_float(doc.root, "fog_end", out_city.fog_end) ||
        out_city.fog_end <= out_city.fog_start)
    {
        return make_err("city.json invalid ground/sky/fog config");
    }

    const cJSON* spawn = cJSON_GetObjectItemCaseSensitive(doc.root, "player_spawn");
    if (!cJSON_IsObject(spawn) ||
        !get_req_float(spawn, "x", out_city.player_spawn.x) ||
        !get_req_float(spawn, "y", out_city.player_spawn.y) ||
        !get_req_float(spawn, "z", out_city.player_spawn.z) ||
        !get_req_float(spawn, "yaw_deg", out_city.player_spawn_yaw_deg))
    {
        return make_err("city.json invalid player_spawn");
    }

    auto parse_flat_rects = [&](const char* key, FlatRectDef* dst, std::size_t max_n, std::size_t& out_n) -> bool {
        const cJSON* arr = cJSON_GetObjectItemCaseSensitive(doc.root, key);
        if (!cJSON_IsArray(arr)) return false;
        const std::size_t count = static_cast<std::size_t>(cJSON_GetArraySize(arr));
        if (count > max_n) return false;
        for (std::size_t i = 0; i < count; ++i)
        {
            const cJSON* item = cJSON_GetArrayItem(arr, static_cast<int>(i));
            if (!cJSON_IsObject(item)) return false;
            FlatRectDef r{};
            if (!get_req_float(item, "x", r.x) ||
                !get_req_float(item, "z", r.z) ||
                !get_req_float(item, "w", r.w) ||
                !get_req_float(item, "d", r.d) ||
                r.w <= 0.0f || r.d <= 0.0f ||
                !get_req_color(item, "color", r.color))
            {
                return false;
            }
            dst[out_n++] = r;
        }
        return true;
    };

    if (!parse_flat_rects("roads", out_city.roads, kMaxRoads, out_city.road_count) ||
        out_city.road_count == 0)
    {
        return make_err("city.json invalid roads array");
    }
    if (!parse_flat_rects("sidewalks", out_city.sidewalks, kMaxSidewalks, out_city.sidewalk_count))
    {
        return make_err("city.json invalid sidewalks array");
    }

    const cJSON* buildings = cJSON_GetObjectItemCaseSensitive(doc.root, "buildings");
    if (!cJSON_IsArray(buildings))
    {
        return make_err("city.json missing buildings array");
    }
    const std::size_t b_count = static_cast<std::size_t>(cJSON_GetArraySize(buildings));
    if (b_count > kMaxBuildings)
    {
        return make_err("city.json exceeds kMaxBuildings");
    }
    for (std::size_t i = 0; i < b_count; ++i)
    {
        const cJSON* item = cJSON_GetArrayItem(buildings, static_cast<int>(i));
        if (!cJSON_IsObject(item)) return make_err("city.json invalid building entry");
        BuildingDef b{};
        if (!get_req_float(item, "x", b.x) ||
            !get_req_float(item, "z", b.z) ||
            !get_req_float(item, "w", b.w) ||
            !get_req_float(item, "h", b.h) ||
            !get_req_float(item, "d", b.d) ||
            b.w <= 0.0f || b.h <= 0.0f || b.d <= 0.0f ||
            !get_req_color(item, "color", b.color))
        {
            return make_err("city.json malformed building fields");
        }
        out_city.buildings[out_city.building_count++] = b;
    }

    const cJSON* landmarks = cJSON_GetObjectItemCaseSensitive(doc.root, "landmarks");
    if (!cJSON_IsArray(landmarks))
    {
        return make_err("city.json missing landmarks array");
    }
    const std::size_t l_count = static_cast<std::size_t>(cJSON_GetArraySize(landmarks));
    if (l_count < kRequiredLandmarks || l_count > kMaxLandmarks)
    {
        return make_err("city.json requires 5..8 landmarks");
    }
    for (std::size_t i = 0; i < l_count; ++i)
    {
        const cJSON* item = cJSON_GetArrayItem(landmarks, static_cast<int>(i));
        if (!cJSON_IsObject(item)) return make_err("city.json invalid landmark object");
        LandmarkDef lm{};
        char kind_buf[24]{};
        if (!copy_req_str(item, "id", lm.id, sizeof(lm.id)) ||
            !copy_req_str(item, "kind", kind_buf, sizeof(kind_buf)) ||
            !parse_landmark_kind(kind_buf, lm.kind) ||
            !copy_req_str(item, "label", lm.label, sizeof(lm.label)) ||
            !copy_req_str(item, "short_tag", lm.short_tag, sizeof(lm.short_tag)) ||
            !get_req_float(item, "x", lm.x) ||
            !get_req_float(item, "z", lm.z) ||
            !get_req_float(item, "w", lm.w) ||
            !get_req_float(item, "h", lm.h) ||
            !get_req_float(item, "d", lm.d) ||
            !get_req_float(item, "interact_x", lm.interact_x) ||
            !get_req_float(item, "interact_z", lm.interact_z) ||
            !get_req_float(item, "interact_radius", lm.interact_radius) ||
            lm.w <= 0.0f || lm.h <= 0.0f || lm.d <= 0.0f || lm.interact_radius <= 0.5f ||
            !get_req_color(item, "color", lm.color))
        {
            return make_err("city.json invalid landmark fields");
        }
        out_city.landmarks[out_city.landmark_count++] = lm;
    }

    const cJSON* npcs = cJSON_GetObjectItemCaseSensitive(doc.root, "npcs");
    if (!cJSON_IsArray(npcs))
    {
        return make_err("city.json missing npcs array");
    }
    const std::size_t n_count = static_cast<std::size_t>(cJSON_GetArraySize(npcs));
    if (n_count > kMaxNpcs)
    {
        return make_err("city.json exceeds 10 NPC cap");
    }
    for (std::size_t i = 0; i < n_count; ++i)
    {
        const cJSON* item = cJSON_GetArrayItem(npcs, static_cast<int>(i));
        if (!cJSON_IsObject(item)) return make_err("city.json invalid npc entry");
        NpcDef npc{};
        char role_buf[16]{};
        if (!copy_req_str(item, "name", npc.name, sizeof(npc.name)) ||
            !copy_req_str(item, "role", role_buf, sizeof(role_buf)) ||
            !get_req_float(item, "ax", npc.ax) ||
            !get_req_float(item, "az", npc.az) ||
            !get_req_float(item, "bx", npc.bx) ||
            !get_req_float(item, "bz", npc.bz) ||
            !get_req_float(item, "speed", npc.speed_mps) ||
            npc.speed_mps < 0.0f || npc.speed_mps > 5.0f ||
            !get_req_color(item, "color", npc.color))
        {
            return make_err("city.json invalid npc fields");
        }
        if (std::strcmp(role_buf, "guard") == 0)
        {
            npc.role = NpcRole::Guard;
        }
        else if (std::strcmp(role_buf, "citizen") == 0)
        {
            npc.role = NpcRole::Citizen;
        }
        else
        {
            return make_err("city.json unknown npc role");
        }
        // Keep NPC colors non-black (>= 90 brightness channel floor check).
        if (npc.color.r < 60 && npc.color.g < 60 && npc.color.b < 60)
        {
            return make_err("city.json npc color must be bright (non-black)");
        }
        out_city.npcs[out_city.npc_count++] = npc;
    }

    return make_ok();
}

ns::country::ValidationResult load_city_map(ns::country::AssetReadFn read_fn,
                                            void* user_ctx,
                                            const char* country_id,
                                            const char* city_id,
                                            CityMapData& out_city)
{
    reset_city_defaults(out_city);
    if (read_fn == nullptr || country_id == nullptr || city_id == nullptr)
    {
        return make_err("load_city_map: invalid args");
    }

    struct Scratch
    {
        char buf[kCityJsonCap]{};
    };
    std::unique_ptr<Scratch> scratch(new (std::nothrow) Scratch());
    if (!scratch)
    {
        return make_err("load_city_map: out of memory");
    }

    char rel_path[160]{};
    std::snprintf(rel_path, sizeof(rel_path), "countries/%s/cities/%s/city.json", country_id, city_id);
    std::size_t bytes_len = 0;
    if (!read_fn(rel_path, scratch->buf, sizeof(scratch->buf), bytes_len, user_ctx))
    {
        char err[ns::country::kMaxErrorBytes]{};
        std::snprintf(err, sizeof(err), "failed to read data/%.160s", rel_path);
        return make_err(err);
    }

    return parse_and_validate_city_json(scratch->buf, bytes_len, out_city);
}

} // namespace ns::world
