# Phase 2 Status & Verification Tracker

Status: **Step 1 implemented; host tests passed; awaiting CI APK build and Redmi 9A verification**.

## Step Progress

| Step | Scope | Status | Evidence |
|---|---|---|---|
| 1 | Input layer (`InputFrame`, touch-ID multi-touch, floating left joystick, right look drag, Interact & Run >= 80 px) | Host-tested; pending CI & Redmi 9A | `test_input_processor` & `test_app_state` passed with `g++ 12.2.0` (`-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror -fno-exceptions -fno-rtti`) |
| 2 | Third-person orbit camera (pitch clamp, smoothing, spring-arm collision) | Not started | - |
| 3 | Placeholder character (walk/run on flat floor) | Not started | - |
| 4 | Animated model loader benchmark (glTF/GLB vs IQM on Redmi 9A) | Not started | - |
| 5 | Debug overlay (FPS, frame time, draw calls/triangles/memory) | Not started | - |
| 6 | Audio SFX playback test on Android | Not started | - |
| 7 | Safe-area insets handling for HUD | Not started | - |

## Step 1 Verification Checklist (Redmi 9A)
- [ ] GitHub Actions `host-tests` (`core_app_state` + `input_processor`) and `build-android-debug` pass (`[Unverified]`).
- [ ] Floating virtual joystick appears at landing point in left 40%, outputs `move_vec` in `[-1, 1]`, and returns to `(0, 0)` on release (`[Unverified]`).
- [ ] Right 60% drag updates `look_delta` cleanly without jump on touch-down (`[Unverified]`).
- [ ] Simultaneous 2-finger test: hold joystick + drag camera, then lift left thumb while keeping right thumb down -> `LookID` stays unchanged and `look_delta` does not jump (`[Unverified]`).
- [ ] `Interact` (`136x104 px` on 1600x720) and `Run` (`136x96 px` on 1600x720) respond cleanly without triggering camera look drag (`[Unverified]`).
- [ ] `R/W TEST` button (`184x84 px` on 1600x720) still runs Phase 1 file write/read check (`PASS`), and pause/resume clears active touches (`Active Touches (0)`) with no stuck touch (`[Unverified]`).
