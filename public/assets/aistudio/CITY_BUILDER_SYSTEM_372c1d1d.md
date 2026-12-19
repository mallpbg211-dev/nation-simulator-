# City Builder System

## Goals
Players shape Tier A cities (and abstractly Tier B regions) through zoning, buildings and infrastructure whose effects feed the economy and opinion systems.

## Building Categories (data: `data/buildings/*.json`)

| Category | Examples | Effects |
|---|---|---|
| Residential | housing blocks, villas | capacity, satisfaction |
| Commercial | markets, malls | jobs, tax base |
| Industrial | factories, warehouses | output, pollution |
| Utilities | power plant, water plant, waste | network capacity |
| Transport | roads, rail, stations, port, airport | travel time, trade |
| Public services | hospital, school, police, fire | needs coverage |
| Government | ministry offices, courts | institution efficiency |
| Defense (strategic) | bases, radar, depots | defense capacity |

Building definition fields: `id, category, size(x,z), cost, build_days, upkeep, jobs, capacity, effects[], model, lod_models[], requires[]`.

## Placement
- Grid: 4 m cell grid inside each 64 m chunk, snapped placement; rotation in 90 degree steps.
- Validation: terrain slope limit, overlap, road access, zoning, funds, required technology/law.
- Preview: ghost model with green/red tint; tap to confirm in City view (`INPUT_AND_CAMERA.md`).

## Infrastructure Networks
| Network | Model |
|---|---|
| Roads | Segment graph with class (street, avenue, highway); capacity and speed per class |
| Power | Producers/consumers per district; capacity balance, blackout events |
| Water and waste | District-level capacity balance |
| Rail/Public transport | Line and station graph; coverage radius |
Networks are simulated at district level (not per vehicle). Visible traffic is cosmetic, driven by district flow values, with a hard vehicle cap.

## Construction Process
1. Player places a project; cost reserved from the budget.
2. Project state: Planned -> Under construction (progress by workers and days) -> Complete.
3. Visible scaffold model stage (2 to 3 stages swap) at Tier 0/1 distance.
4. Completion updates network capacity and effects next daily tick.
Delays can come from funding gaps, corruption, weather, or strikes (events).

## Zoning and Districts
Districts have zone type, land value, density, pollution, crime and services coverage indices; updated daily from nearby buildings and networks. Indices feed cohort satisfaction.

## Rendering Constraints
Static buildings are merged per chunk to reduce draw calls (no hardware instancing on GLES 2.0 baseline). Limits per chunk: <= 12 draw calls and a triangle budget in `PERFORMANCE_GUIDELINES.md`. Each building needs 2 LOD levels plus a far silhouette.

## Save Data
Only placed buildings, projects and edited roads are saved (as deltas over the generated city seed); see `SAVE_AND_DATA_SYSTEM.md`.

## Tier B Regions
No placement. The player allocates regional infrastructure investment, which converts to index changes.

## Dependencies
`construction` depends on `world`, `economy` (cost, upkeep), `government` (laws/permits), `npc` (workers). Rendering of buildings is in `graphics`; `construction` never calls raylib directly.
