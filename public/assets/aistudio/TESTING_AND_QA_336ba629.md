# Testing and QA

## Test Levels

| Level | Scope | Where | Tool |
|---|---|---|---|
| Unit | Simulation logic (economy, government, diplomacy, events, save) | Host build (dev convenience only, never shipped) | C++ test framework (choice U-23) via CTest |
| Data validation | Country/event/building JSON vs. schema | Host + CI | Validator executable |
| Integration | Multi-system scenarios, save/load round trip, 1-year headless sim | Host + CI | Headless runner |
| Device smoke | Install, launch, landscape, 60 s stability | Redmi 9A | Manual + adb scripts |
| Performance | Frame time, memory, thermal | Redmi 9A | Debug overlay, adb dumpsys |
| Usability | Touch controls, HUD readability | Device | Playtest checklist |
| Regression | Previous bugs, saves from older versions | CI + device | Fixtures |

Simulation modules are raylib-free to make host testing possible (`CODING_STANDARDS.md`).

## Determinism Tests
Same seed + same inputs => identical state hash after N days. Compare host and device hashes for a fixed scenario (U-14 float determinism).

## Test Matrix
| Dimension | Values |
|---|---|
| Device | Redmi 9A (primary, required); other Android devices (optional, informational) |
| Orientation | landscape both directions |
| Lifecycle | background/foreground, screen off/on, incoming call, low memory |
| Storage | low free space, corrupted save |
| Locale | English first; others as localized |

## Mandatory Device Checks per Milestone
1. Fresh install and upgrade-over-install keep saves.
2. Landscape only in every screen, including loading, dialogs and keyboard.
3. 30-minute session with no crash, memory growth < 10%.
4. Save/load 20 times in a row.
5. Touch: simultaneous joystick + camera drag, no stuck touches.
6. Performance numbers recorded vs. `PERFORMANCE_GUIDELINES.md`.

## Bug Severity
| Level | Definition | Action |
|---|---|---|
| S1 | Crash, data loss, portrait orientation, build failure | Fix before any further feature work |
| S2 | Major feature broken, frame time > budget by 30% | Fix in current phase |
| S3 | Minor functional/UI problem | Schedule |
| S4 | Cosmetic | Backlog |

## Evidence Rule
A test "passed" only with a log, CI run link, or recorded device result. Claims without evidence are invalid (`AI_DEVELOPMENT_RULES.md`).

## CI Gates
Build APK (armeabi-v7a), run host unit tests, run data validation, check APK ABI contents, run static checks (format/warnings). See `GITHUB_ACTIONS_BUILD.md`.

## Acceptance Checklists
Each phase in `IMPLEMENTATION_ROADMAP.md` lists acceptance criteria; QA keeps the completed checklist in `docs/qa/phase_N.md` with evidence.

## Unresolved
Choice of test framework (U-23), automated on-device UI tests (likely manual initially).
