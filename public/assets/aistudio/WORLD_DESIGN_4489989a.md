# World Design

## World Layers

| Layer | Contents | Simulation |
|---|---|---|
| Global | Country list, map, trade routes, global events | Monthly tick |
| National | Regions, provinces, national indices | Daily/monthly tick |
| City/Region (Tier A only) | Explorable 3D area | Per-frame (near) + daily (far) |
| Local | Chunk of 64 m x 64 m | Streamed |

## Country Data (data-driven)
Each country is a folder under `data/countries/<iso3>/`:

```text
data/countries/IDN/
  profile.json        # name, capital, population, area, government_type, currency
  economy.json        # GDP, sectors, tax rates, debt, trade partners
  government.json     # ministries, parliament seats, parties
  regions.json        # provinces with population/resources
  tiers.json          # "A" | "B" | "C", explorable city list
  cities/<id>/city.json   # Tier A only: layout seed, districts, landmarks
  localization/en.json
```
Rules: the engine contains no country names or values. A schema version field (`"schema": 1`) is mandatory. A validator in `tests/` rejects invalid data at load time with a readable error.

## Country Selection
List with search, flag/emblem, Tier badge, difficulty rating, summary stats (population, GDP, stability, relations), start date. Selecting a country loads its data and generates or loads its Tier A city.

## Global Map
2D flat map (default) for OpenGL ES 2.0 performance; a 3D globe is optional (U-12). Map data: simplified country polygons plus province polygons, stored as compact binary built by the asset pipeline from open-licensed geodata (license check required).

## Explorable Cities (Tier A)
- Layout: hand-authored landmarks plus procedural fill from a seed and district rules (residential, commercial, industrial, government, rural).
- Streaming: 64 m chunks; load radius 2 chunks (5 x 5 = 25 chunks); unload hysteresis 1 chunk; background loading budget in `PERFORMANCE_GUIDELINES.md`.
- Chunk contents: terrain tile, building instances, road segments, props, NPC spawn points, nav data.
- Distant view: simplified silhouettes or billboards beyond the loaded ring; fog hides the ring edge.
- Fast travel: between unlocked districts and between Tier A cities of the same country (loading screen, landscape).

## Terrain
Heightmap tiles per chunk (low resolution, e.g. 33 x 33 vertices, tunable), splat-free: use 2 to 3 blended textures baked per tile or vertex colors. Water as a flat plane with a simple animated texture.

## Environments (biomes)
Temperate, tropical, arid, cold, coastal, mountain. Each biome selects a texture set, vegetation set, weather table and resource table (`EVENTS_AND_SIMULATION.md`).

## Coordinates and Units
Meters, Y-up, right-handed (raylib default). World origin per city; floating-point precision is kept by recentering at chunk borders (floating origin).

## Landmarks
Government buildings (palace, parliament, ministries, courts), airport/port, markets, hospitals, schools, stations. Landmarks are authored assets referenced from `city.json`.

## Assumptions
- Real geography is abstracted, not surveyed. Cities are inspired layouts, not replicas.
- Only a handful of cities can be authored at launch (U-10).
