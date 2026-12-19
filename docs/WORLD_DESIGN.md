# World Design (Playable Slice Alignment)

## World Layers

| Layer | Contents | Simulation |
|---|---|---|
| Global | Country list (`assets/data/countries/index.json`), map, trade routes | Monthly tick |
| National | Regions, provinces, national indices | Daily/monthly tick |
| City/Region (Tier A only) | Explorable 3D area | Per-frame (near) + daily (far) |
| Local | Chunk of 64 m x 64 m | Streamed / block-merged |

## Country & Time Data (Data-Driven inside APK `assets/data/`)
All runtime data lives under `assets/data/` so Gradle packages it directly into the Android APK (`AAssetManager` reads `data/...` via raylib `LoadFileData`):

```text
assets/data/
  time_config.json          # schema: 1, real_seconds_per_game_hour, calendar, speeds [Jeda, 1x, 2x, 3x]
  countries/
    index.json              # schema: 1, ordered list of available country IDs
    IDN/                    # real country (game-balance numbers only, no real persons)
      profile.json          # name, capital, government_type, head_title, npc_greeting, flag_colors, president_first_names/last_names
      economy.json          # is_game_balance_only: true, balance_note, starting_budget_units, tax/health/education %
      government.json       # approval_initial, stability_initial, parliament seats, ministries[]
      tiers.json            # tier ("A"), default_city_id
      cities/<id>/city.json # (Langkah 2) city blocks, roads, sidewalks, palace/parliament/ministries landmarks, NPC waypoints
    NUS/                    # fictional presidential republic
    VAL/                    # fictional presidential republic
```

Rules:
- Engine C++ contains **no** hardcoded country names, president names, economy numbers, or time speed tables.
- A schema version field (`"schema": 1`) is mandatory in every JSON file.
- Every economic starter file marks `"is_game_balance_only": true` so gameplay tuning numbers are never mistaken for official statistics.
- A C++ validator backed by `cJSON v1.7.18` (`tests/test_country_loader.cpp`) rejects missing fields, invalid ranges, and mismatched schema versions at load time with a readable error.

## Country Selection & President Role
- Selecting a country loads its validated data bundle (`profile.json`, `economy.json`, `government.json`, `tiers.json`).
- The player character is the head of government (presidential republic) with title (`head_title`) and NPC greeting (`npc_greeting`) defined per country.
- The president's name is generated deterministically from the country's `president_first_names` and `president_last_names` pools (no real historical/public figures).

## Explorable Cities (Tier A — Planned for Langkah 2)
- After selecting a country, the player spawns in front of the Presidential Palace in an already-built placeholder city loaded from `assets/data/countries/<id>/cities/<id>/city.json`.
- City includes roads, sidewalks, merged static building blocks (`<= 150` draw calls, `<= 100k` triangles, distance culling, linear fog), and 5 interactive landmarks (Presidential Palace, Parliament, Finance Ministry, Health Ministry, Education Ministry), plus up to 10 shared-skeleton NPCs (palace guards + sidewalk citizens).
