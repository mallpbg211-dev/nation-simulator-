# Technical Architecture

## Principles
1. Rendering, simulation, input, gameplay, data and persistence are separate layers.
2. Simulation modules are raylib-free and unit-testable on a host build.
3. Data-driven content; no country-specific code.
4. Fixed-step deterministic simulation.
5. No dynamic allocation in per-frame hot paths (pools and arenas).

## Layers

```text
 [ ui ]  [ camera ] [ character ] [ animation ]        presentation / gameplay
    |        |           |             |
 [ government economy construction diplomacy defense events npc environment ]  simulation
    |
 [ country (data) world physics ]                      domain / spatial
    |
 [ graphics ]  [ input ]  [ platform ]  [ save ]       services
    |
 [ core ]   logging, math helpers, memory, RNG, time, job queue, ids, config
```
Dependencies only point downward. Simulation modules communicate through events and read-only state views, never by calling each other's internals.

## Module Responsibilities and Dependencies

| Module | Responsibility | Depends on | raylib allowed |
|---|---|---|---|
| core | Types, logging, assert, arena/pool allocators, RNG, event bus, job queue | none | No |
| platform | Android lifecycle, paths, storage, window/orientation, timing | core | Yes (raylib core) |
| graphics | Render passes, models, shaders, LOD, culling, debug draw | core, platform | Yes |
| input | Touch, gestures, virtual controls, action mapping | core, platform | Yes |
| camera | Third-person, city, strategic cameras | core, input, world | Yes (math) |
| character | Player controller, interaction | core, input, physics, animation | No (uses interfaces) |
| animation | Clips, blending state machine, skinning data | core, graphics | Yes |
| physics | Collision shapes, queries, capsule movement | core, world | No |
| world | Chunks, streaming, terrain, navigation data | core, country | No |
| country | Data loading, schemas, validation, localization | core | No |
| npc | Tiers, routines, pooling, cohorts-to-crowds | core, world, animation | No |
| government | Institutions, policies, laws, elections | core, country | No |
| economy | Sectors, budget, trade, prices | core, country | No |
| construction | Placement, projects, networks | core, world, economy | No |
| diplomacy | Relations, treaties, AI nations | core, country, economy | No |
| defense | Strategic military model, conflicts | core, economy, diplomacy | No |
| events | Event engine, triggers, effects | all simulation (read), core | No |
| environment | Time, calendar, weather, resources, disasters | core, country | No |
| ui | HUD, menus, screens, widgets, localization display | core, graphics, input | Yes |
| save | Serialization, versioning, slots | core, platform | No |

Composition root: `src/core/app.cpp` (or `src/main.cpp`) builds the game state and runs the loop; it is the only place allowed to know every module.

## Main Loop

```text
init platform/raylib -> load config -> load data (country list) -> main menu state machine
loop: poll input -> accumulate dt -> while (acc >= 1/30) sim.step() -> update camera/anim -> render -> present
```
Game states: Boot, MainMenu, CountrySelect, Loading, Playing(Ground|City|Strategic|Global), Paused, Settings.

## State and Data Ownership
- `GameState` holds all simulation state in plain structs (POD where possible) for cheap saving.
- Static data (definitions) is immutable after load and referenced by IDs.
- IDs are 32-bit integers with string tables for debugging.

## Threading (provisional, U-16)
Default single-threaded. One optional worker for chunk loading/decompression and save writes. All GL calls on the main thread only. Shared data uses message passing, not locks inside simulation.

## Error Handling
No exceptions in simulation code; return status codes. Logging to Android logcat and a rolling file in app storage. Asserts compile out in release except for data validation errors.

## Memory Budget (initial, see `PERFORMANCE_GUIDELINES.md`)
Arena per subsystem with fixed capacity. A debug overlay displays usage. Out-of-budget is a test failure.

## Build Configurations
Debug (asserts, logging), Release (optimized, `-O2`; `-Os` per-module only if measured), and a Host-Test configuration used for simulation unit tests (not a shipped target).

## Unresolved
Choice of JSON parser (U-17), ECS vs. plain structs (decided: plain structs and arrays; revisit if profiling demands), scripting for events (decided: none, data only).
