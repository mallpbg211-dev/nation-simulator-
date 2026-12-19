# Performance Guidelines (Xiaomi Redmi 9A)

## Device Profile
| Item | Value (verify on actual unit) |
|---|---|
| SoC | MediaTek Helio G25, 8x Cortex-A53, 32-bit app target |
| GPU | PowerVR GE8320 |
| RAM | 2 GB (OS and services use a large share) |
| Display | 720x1600 (landscape 1600x720) |
| Android | 10 (API 29) as shipped |
| Storage | eMMC (slow random IO) |

## Targets (initial, tunable after device measurement)

| Metric | Budget |
|---|---|
| Frame rate | ~30 FPS (33.3 ms), fixed sim step 1/30 s |
| Frame split | Sim <= 6 ms, render CPU <= 14 ms, UI <= 3 ms, headroom >= 10 ms |
| App memory (RSS) | <= 700 MB hard ceiling, <= 550 MB typical |
| Texture memory | <= 192 MB |
| Draw calls | <= 150 per frame |
| Visible triangles | <= 100k per frame |
| Tier 0 NPCs / Tier 1 NPCs | <= 20 / <= 80 |
| Cosmetic vehicles | <= 15 |
| Loaded chunks | 25 (5 x 5), chunk load <= 8 ms per frame slice |
| Cold start to menu | <= 10 s |
| Save write | no frame hitch > 50 ms |
| APK size | <= 500 MB soft cap (verify store limits if distributed) |
Numbers are hypotheses until profiled; update this table with measured values.

## Techniques (mandatory)
- **LOD and distance culling**: three LODs, silhouette far field.
- **Frustum culling**: chunk and object AABBs.
- **Area streaming**: 64 m chunks, background loading, hysteresis.
- **Object pooling**: NPCs, vehicles, particles, UI items.
- **Texture optimization**: atlases, <= 1024 typical, mipmaps, compression where verified.
- **Simplified distant NPC simulation**: three tiers (`CHARACTER_AND_NPC.md`).
- **Static mesh merging** per chunk; no hardware instancing assumption.
- **Time-slicing** of monthly simulation and pathfinding.
- **No per-frame allocation**; arenas and fixed-capacity containers.
- **Shader discipline**: `mediump`, minimal texture reads and branches.

## Thermal and Battery
Sustained load throttles low-end SoCs. Provide a 30/20 FPS cap option and a "battery saver" quality preset; measure 30-minute sessions (frame time drift).

## Quality Presets
| Setting | Low | Medium (default) |
|---|---|---|
| Render distance | 2 chunks, short fog | 2 chunks, longer fog |
| NPC caps | 10 / 40 | 20 / 80 |
| Texture size | halve | full |
| Render scale | 75% (U-18) | 100% |
| Particles | off | limited |

## Profiling Process
1. Debug overlay: frame time, CPU phases, draw calls, triangles, memory.
2. Capture on device (`adb shell dumpsys gfxinfo`, `adb shell dumpsys meminfo <package>`; verify commands on device), plus simple built-in timers.
3. Record results in `docs/perf_log.md` per milestone (date, build, scene, numbers).
4. Regressions beyond 10% fail the phase acceptance (`TESTING_AND_QA.md`).

## Rules for Contributors
- No feature merges if it breaks the budget without a recorded exception.
- Optimize only with measurements; record before/after.
- Never test performance in desktop builds only.

## Unresolved
Real RAM headroom under typical OS load, thermal curve, true draw-call ceiling on GE8320 (to measure in Phases 1 to 3).
