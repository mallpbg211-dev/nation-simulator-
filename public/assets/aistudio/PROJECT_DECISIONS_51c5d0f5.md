# Project Decisions and Constraints

## Fixed Decisions (change only with explicit authorization)

| ID | Decision | Notes |
|---|---|---|
| D-01 | Project name: NATION SIMULATOR | |
| D-02 | Language: C++ (C++17) | |
| D-03 | Framework: raylib | Pinned version recorded after Phase 1 |
| D-04 | Graphics: realistic-style 3D on OpenGL ES 2.0 baseline | "Realistic" scoped in `ENGINE_AND_RENDERING.md` |
| D-05 | Native Android APK, no WebView | |
| D-06 | ABI: armeabi-v7a only | |
| D-07 | Target device: Xiaomi Redmi 9A (2 GB, PowerVR GE8320) | |
| D-08 | Landscape only for all screens | Manifest `sensorLandscape` (provisional detail) |
| D-09 | Local save storage only | |
| D-10 | Build automation: GitHub Actions | |
| D-11 | Main development environment: Google AI Studio | |
| D-12 | Data-driven countries; no hardcoded country data in engine | |
| D-13 | Initial performance target ~30 FPS, subject to device testing | |
| D-14 | Build pipeline verified (Phase 1) before large-scale world work | |

## Provisional Decisions (reviewed at the noted phase)

| ID | Decision | Review |
|---|---|---|
| P-01 | Tiered scope A/B/C for countries | Phase 3 |
| P-02 | Plain structs + arrays instead of an ECS library | Phase 4 |
| P-03 | Fixed sim step 1/30 s; sim and render in one thread by default | Phase 2 |
| P-04 | 64 m chunks, 5 x 5 loaded | Phase 3 |
| P-05 | Cohort-based citizen model | Phase 5 |
| P-06 | Static mesh merging instead of instancing | Phase 3 |
| P-07 | Defense is strategic-only (no tactical combat) | Phase 6 |
| P-08 | Peaceful demonstrations only; no violence simulation | Phase 6 |
| P-09 | Single-player, offline | Post-release |

## Open Questions / Unresolved Assumptions

| ID | Question | Needed by |
|---|---|---|
| U-01 | Exact NDK, AGP, Gradle, JDK, raylib versions that build for ARMv7 | Phase 1 |
| U-02 | raylib Android integration method (CMake `PLATFORM=Android` vs. provided Makefile/gradle template) | Phase 1 |
| U-03 | `sensorLandscape` vs `landscape` | Phase 1 |
| U-04 | Writable storage path behavior in raylib on Android | Phase 1 |
| U-05 | Behavior on app pause/resume (GL context, assets reload) | Phase 1 |
| U-06 | Real measured frame budget on Redmi 9A | Phase 2 |
| U-07 | glTF skinning/animation support and cost in pinned raylib on ES2 | Phase 2 |
| U-08 | Texture compression strategy (ETC1 vs. uncompressed) | Phase 3 |
| U-09 | Final RAM ceiling under real OS load | Phase 3 |
| U-10 | Number of Tier A countries/cities at v1.0 | Phase 3 |
| U-11 | Election cadence/term-limit modeling per government type | Phase 4 |
| U-12 | 2D map vs. 3D globe | Phase 3 |
| U-13 | Ideology axes count | Phase 4 |
| U-14 | Float determinism between host and ARMv7 | Phase 4 |
| U-15 | Calendar mapping (30-day months vs. real calendar) | Phase 4 |
| U-16 | Worker thread usage | Phase 3 |
| U-17 | JSON parser choice and binary data pack format | Phase 3 |
| U-18 | Render scale via render texture on GE8320 | Phase 8 |
| U-19 | Lightmaps | Phase 3 |
| U-20 | Soft keyboard behavior in landscape | Phase 4 |
| U-21 | Save compression | Phase 4 |
| U-22 | Source asset storage (Git LFS vs. external) | Phase 2 |
| U-23 | Unit test framework | Phase 3 |
| U-24 | Release format (APK vs. AAB), distribution channel | Phase 9 |
| U-25 | Licensing for geodata, flags, fonts, audio | Phase 3 |

## Decision Log
| Date | Decision | Reason | Alternatives | Impact |
|---|---|---|---|---|
| (Phase 0) | Documentation foundation v0.1 created | Start of project | n/a | All docs |

## Rule
Contradictions between documents are bugs: resolve by updating the document that is wrong and recording the decision here.
