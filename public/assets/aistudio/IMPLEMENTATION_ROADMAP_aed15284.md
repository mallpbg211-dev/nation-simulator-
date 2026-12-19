# Implementation Roadmap

Rule: no phase starts until the previous phase's acceptance criteria are met with evidence. No large-scale world work before Phase 1 passes.

## Phase 0: Documentation and Project Foundation
- **Objectives**: coherent documentation, repository skeleton, decisions locked.
- **Tasks**: finalize 24 docs; create repo with folders, `.gitignore`, license; choose open decisions that block Phase 1 (U-01 to U-05).
- **Dependencies**: none.
- **Deliverables**: this documentation set, empty repo skeleton.
- **Acceptance**: docs reviewed for contradictions; `PROJECT_DECISIONS.md` approved.

## Phase 1: Minimal Native Android APK Proof of Concept
- **Objectives**: prove toolchain on the target device.
- **Tasks**: pin toolchain; build raylib for armeabi-v7a; native activity; landscape manifest; rotating cube; FPS counter; write/read file test; pause/resume handling; GitHub Actions build and artifact.
- **Dependencies**: Phase 0.
- **Deliverables**: installable debug APK, CI workflow, verified `ANDROID_BUILD_GUIDE.md`.
- **Acceptance**: criteria in `ANDROID_BUILD_GUIDE.md` (Phase 1 Acceptance), CI green on clean checkout.

## Phase 2: Character, Camera and Touchscreen Controls
- **Objectives**: playable avatar in a test scene.
- **Tasks**: input layer; virtual joystick; orbit camera with collision; character model + idle/walk/run; model/animation loader test (glTF, IQM); debug overlay; audio test.
- **Dependencies**: Phase 1.
- **Deliverables**: test-scene APK, format decision for models.
- **Acceptance**: multi-touch works; >= 30 FPS in test scene on device; no portrait; loader verdicts documented.

## Phase 3: Basic 3D World and Country Selection
- **Objectives**: streaming world and data-driven country selection.
- **Tasks**: chunk streaming; terrain tiles; buildings placeholder; sky/day-night; country data loader and validator; country selection UI; one Tier A city slice.
- **Dependencies**: Phase 2.
- **Deliverables**: walkable city slice for 1 country, 3 selectable countries (data only).
- **Acceptance**: adding a country needs only data; budgets from `PERFORMANCE_GUIDELINES.md` met; memory stable for 30 minutes.

## Phase 4: Government Simulation
- **Objectives**: institutions and policy effects.
- **Tasks**: government types, cabinet, policies/laws, parliament votes, approval/stability, elections; strategic UI screens; save v1.
- **Dependencies**: Phase 3.
- **Deliverables**: playable governing loop (without full economy detail).
- **Acceptance**: unit tests pass; save/load round trip; deterministic hash test.

## Phase 5: Economy and City Building
- **Objectives**: economic model and construction.
- **Tasks**: sectors, budget, taxes, inflation, trade (basic); placement, projects, networks; visible construction; cohorts to satisfaction.
- **Dependencies**: Phase 4.
- **Deliverables**: full domestic management loop.
- **Acceptance**: 10-year headless sim stable (no NaN, no runaway); monthly tick within budget on device.

## Phase 6: Diplomacy and Global Simulation
- **Objectives**: world beyond the player's country.
- **Tasks**: relations, treaties, AI nations, trade flows, strategic defense/conflicts, events engine content pack 1, public opinion/protests/media.
- **Dependencies**: Phase 5.
- **Deliverables**: global loop with Tier B/C simulation.
- **Acceptance**: AI nations behave plausibly in 20-year test; no event deadlocks; performance budget kept.

## Phase 7: Open-World Expansion
- **Objectives**: more cities, richer ground life.
- **Tasks**: additional Tier A cities, NPC routines, vehicles, weather/disasters, fast travel, audio.
- **Dependencies**: Phase 6.
- **Deliverables**: content-complete beta scope.
- **Acceptance**: NPC tiers within caps; streaming without hitches > 50 ms.

## Phase 8: Optimization and Testing
- **Objectives**: meet performance and stability goals.
- **Tasks**: profiling passes, memory trimming, thermal tests, bug bash, save migration tests, localization pass, accessibility.
- **Dependencies**: Phase 7.
- **Deliverables**: release candidates, perf log.
- **Acceptance**: no S1/S2 open; 30 FPS target met or documented revised target.

## Phase 9: Release Preparation
- **Objectives**: shippable build.
- **Tasks**: release signing, store listing assets, privacy statement, final licenses audit, versioning, crash logging policy, documentation final.
- **Dependencies**: Phase 8.
- **Deliverables**: signed release APK/AAB decision (U-24), release notes.
- **Acceptance**: clean-install and upgrade tests pass on the target device.

## Dependency Overview
```text
P0 -> P1 -> P2 -> P3 -> P4 -> P5 -> P6 -> P7 -> P8 -> P9
```
No parallel phases until a team and CI maturity justify it (record exceptions in `PROJECT_DECISIONS.md`).

## First Implementation Milestone
**M1 = Phase 1 deliverable**: a minimal installable landscape APK, built by GitHub Actions, verified on a Redmi 9A.
