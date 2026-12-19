# Feature Tracker

Status values: `Not started`, `In progress`, `Done (evidence)`, `Blocked`, `Cut`. Priority: P0 (must), P1 (should), P2 (could).
Update this file in the same change that alters a feature's status, with evidence links for `Done`.

| ID | Feature | Phase | Priority | Status |
|---|---|---|---|---|
| F-001 | Documentation set (24 files) | 0 | P0 | Done (24 docs uploaded & reviewed) |
| F-002 | Repo skeleton and CMake root | 0/1 | P0 | Done (CI 2026-12-19 02:35 UTC) |
| F-003 | Android native landscape APK | 1 | P0 | Done (Redmi 9A landscape + cube + FPS + pause/resume) |
| F-004 | GitHub Actions APK build | 1 | P0 | Done (CI 2026-12-19 02:35 UTC; lib/armeabi-v7a/libmain.so 1.395.208 B) |
| F-005 | File write/read test on Android | 1 | P0 | Done (Redmi 9A PASS) |
| F-006 | Debug overlay (FPS, memory) | 1/2 | P0 | In progress (hidden by default; shows FPS, draw calls/150, triangles/100k, R/W, pos, sim RNG; device check pending) |
| F-007 | Input layer + virtual joystick | 2 | P0 | Done (Redmi 9A Step 1 verified; safe-area updated) |
| F-008 | Third-person camera with collision | 2 | P0 | Done (Redmi 9A Step 2A verified) |
| F-009 | Player character + animations | 2 | P0 | Done (Redmi 9A Step 3B verified; upgraded to President GLB w/ suit, tie, flag pin — pending device check) |
| F-010 | Model/animation loader verification | 2 | P0 | In progress (GLB PASS on Redmi 9A ~52 FPS; IQM black bug root-caused & fixed via `IQM_COLOR` + diffuse fallback tex; IQM visual re-test pending) |
| F-011 | Chunk streaming | 3 | P0 | Not started |
| F-012 | Terrain + sky + day/night | 3 | P0 | In progress (static merged terrain/roads/sidewalks/blocks + sky/city layout from `city.json`; dynamic day/night pending) |
| F-013 | Data-driven country loader + validator | 3 | P0 | In progress (`cJSON v1.7.18` + 3 countries + `simulation_config.json` + 3 `city.json` validated via host `ctest`; pending ARMv7 CI & Redmi 9A) |
| F-014 | Country selection UI | 3 | P0 | In progress (`Pilih Negara` + `Mulai Memerintah` + `Muat Simpanan` + `Mode Debug`; host layout tests PASS; pending Redmi 9A) |
| F-015 | Government types, cabinet, policies | 4 | P0 | In progress (Presidential republic; Palace + Finance/Health/Education ministries playable & unit-tested; pending Redmi 9A) |
| F-016 | Parliament and laws | 4 | P1 | In progress (4 data-driven bills + seeded deterministic Coalition/Center/Opposition faction voting; host tests PASS) |
| F-017 | Approval, stability, elections | 4 | P0 | In progress (Approval & Stability driven by tax/programs/briefing/monthly ticks; host determinism PASS; elections pending) |
| F-018 | Save/load v1 with versioning | 4 | P0 | In progress (Binary `NSIM` v1 + header/payload CRC32 + atomic `.tmp`/`.bak` fallback; host corruption tests PASS; Android `internalDataPath` pending) |
| F-019 | Economy core (GDP, budget, taxes) | 5 | P0 | In progress (Data-driven Laffer tax curve, revenue/expense, monthly budget updates; host tests PASS) |
| F-020 | Inflation, interest, debt | 5 | P1 | Not started |
| F-021 | Building placement and projects | 5 | P0 | Not started |
| F-022 | Infrastructure networks | 5 | P1 | Not started |
| F-023 | Cohort-based citizens | 5 | P0 | Not started |
| F-024 | NPC tiers and routines | 3 to 7 | P0 | In progress (10 bright non-black guard/citizen NPCs patrolling waypoints from `city.json`; host tests PASS; pending Redmi 9A) |
| F-025 | Diplomacy and treaties | 6 | P0 | Not started |
| F-026 | Trade flows and sanctions | 6 | P1 | Not started |
| F-027 | Strategic defense and conflicts | 6 | P1 | Not started |
| F-028 | Event engine + content pack 1 | 6 | P0 | Not started |
| F-029 | Public opinion, media, peaceful protests | 6 | P1 | Not started |
| F-030 | Weather and environment | 7 | P1 | Not started |
| F-031 | Additional Tier A cities | 7 | P1 | Not started |
| F-032 | Vehicles (cosmetic traffic) | 7 | P2 | Not started |
| F-033 | Audio (music, ambience, SFX) | 2 to 7 | P1 | Not started |
| F-034 | Settings and quality presets | 8 | P1 | Not started |
| F-035 | Localization beyond English | 8/9 | P2 | Not started |
| F-036 | Release signing and packaging | 9 | P0 | Not started |

## Change Rules
Features are never silently removed: mark `Cut` with a reason and date, and update dependent docs.
