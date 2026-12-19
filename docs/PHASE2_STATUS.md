# Phase 2 Status & Verification Tracker

Status: **Step 1 verified on Redmi 9A; Steps 2 (Part A) & 3 (Part B) implemented and host-tested; awaiting CI APK build and Redmi 9A verification**.

## Step Progress

| Step | Scope | Status | Evidence |
|---|---|---|---|
| 1 | Input layer (`InputFrame`, touch-ID multi-touch, floating left joystick, right look drag, Interact & Run >= 80 px, configurable safe-area insets) | Verified on Redmi 9A (safe-area margins refined in Steps 2-3) | `test_input_processor` passed (`g++ 12.2.0` strict flags) + Redmi 9A Step 1 verified |
| 2 (A) | Third-person orbit camera (`look_delta`, pitch `-10..60` deg, zoom clamp, smoothing, FOV `60`, near `0.3`, floor spring-arm collision) | Host-tested; pending CI & Redmi 9A | `test_orbit_camera` passed (`g++ 12.2.0` strict flags) |
| 3 (B) | Placeholder capsule character (camera-relative `move_vec`, walk `1.6 m/s` / run `4.0 m/s`, smooth facing yaw, flat floor) | Host-tested; pending CI & Redmi 9A | `test_player_controller` passed (`g++ 12.2.0` strict flags) |
| 4 | Animated model loader benchmark (glTF/GLB vs IQM on Redmi 9A) | Not started | - |
| 5 | Debug overlay (FPS, frame time, draw calls/triangles/memory) | Not started | - |
| 6 | Audio SFX playback test on Android | Not started | - |
| 7 | Safe-area insets handling for HUD | Partially started (`SafeAreaInsets` added in `TouchLayout`) | - |

## Step 2 (Part A) Verification Checklist — Orbit Camera (Redmi 9A)
- [ ] Dragging on right 60% orbits camera smoothly around the character without initial jump (`[Unverified]`).
- [ ] Pitch clamps cleanly at `-10` deg (upward look) and `+60` deg (overhead look) (`[Unverified]`).
- [ ] When pitching downward near the floor (`-10` deg), `hit=YES` triggers in Debug HUD and camera stays above floor without clipping through (`near=0.3`, `FOV=60`) (`[Unverified]`).

## Step 3 (Part B) Verification Checklist — Placeholder Capsule Character (Redmi 9A)
- [ ] Capsule stands cleanly on the flat 48x48m floor with ground blob shadow (`[Unverified]`).
- [ ] Pushing joystick UP moves character in the camera's forward direction even after orbiting the camera (`[Unverified]`).
- [ ] Walk speed shows `1.60 m/s` (`RUN OFF`) and Run speed shows `4.00 m/s` (`RUN ON`) (`[Unverified]`).
- [ ] Capsule visor smoothly rotates toward movement direction; tapping `INTERACT` highlights capsule (`[Unverified]`).
- [ ] Right-side buttons (`INTERACT`, `RUN`, `DEBUG`, `R/W TEST`) sit clear of Android navigation bar; `[DEBUG]` toggles compact panel and Phase 1 rotating cube (`[Unverified]`).
