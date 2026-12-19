# Phase 2 Status & Verification Tracker

Status: **Steps 1, 2 (A), and 3 (B) verified on Redmi 9A; Step 4 (animated GLB vs IQM loader & 1/5/10/20 instance benchmark) implemented and host-tested, awaiting CI APK build and Redmi 9A verification**.

## Step Progress

| Step | Scope | Status | Evidence |
|---|---|---|---|
| 1 | Input layer (`InputFrame`, touch-ID multi-touch, floating left joystick, right look drag, Interact & Run >= 80 px, configurable safe-area insets) | Verified on Redmi 9A | `test_input_processor` passed (`g++ 12.2.0` strict flags) + Redmi 9A verified |
| 2 (A) | Third-person orbit camera (`look_delta`, pitch `-10..60` deg, zoom clamp, smoothing, FOV `60`, near `0.3`, floor spring-arm collision) | Verified on Redmi 9A | `test_orbit_camera` passed (`g++ 12.2.0` strict flags) + Redmi 9A verified |
| 3 (B) | Placeholder capsule character (camera-relative `move_vec`, walk `1.6 m/s` / run `4.0 m/s`, smooth facing yaw, flat floor) | Verified on Redmi 9A | `test_player_controller` passed (`g++ 12.2.0` strict flags) + Redmi 9A verified |
| 4 | Animated model loader benchmark (glTF/GLB vs IQM on Redmi 9A, 1/5/10/20 instances) | Host-tested; pending CI & Redmi 9A | `test_model_bench_state` + `test_input_processor` passed (`g++ 12.2.0` strict flags); test assets generated via `tools/generate_test_models.py` |
| 5 | Debug overlay (FPS, frame time, draw calls/triangles/memory) | Not started | - |
| 6 | Audio SFX playback test on Android | Not started | - |
| 7 | Safe-area insets handling for HUD | Partially started (`SafeAreaInsets` added in `TouchLayout`) | - |

## Step 4 Model Loader & Stress Test Results (Redmi 9A)

Note from `raylib 5.5` source inspection (`src/rmodels.c` & `src/utils.c`):
- `LoadFileData` routes through `fopen` -> `android_fopen` -> `AAssetManager_open`, reading APK `assets/` paths directly (e.g. `test_models/humanoid_test.glb`, `test_models/humanoid_test.iqm`). (`FileExists` uses POSIX `access()` and is avoided for APK assets.)
- `UpdateModelAnimation(Model, ModelAnimation, int frame)` performs **CPU skinning** on `mesh.vertices` / `mesh.normals` into `mesh.animVertices` / `mesh.animNormals` and calls `rlUpdateVertexBuffer(mesh.vboId[0/2], ...)` each animation update (verified from `raylib 5.5` `src/rmodels.c` for OpenGL ES 2.0).
- Final format selection is **not** decided yet; cells below remain pending until Redmi 9A test results are reported.

| Format | Berhasil di perangkat (ya/tidak) | Waktu muat (ms) | FPS untuk 1/5/10/20 model | Catatan |
|---|---|---|---|---|
| GLB (`test_models/humanoid_test.glb`) | _Menunggu uji Redmi 9A_ | - | - / - / - / - | 12 bone, anim `idle` & `walk`, generator `tools/generate_test_models.py` (CC0-1.0) |
| IQM (`test_models/humanoid_test.iqm`) | _Menunggu uji Redmi 9A_ | - | - / - / - / - | 12 bone, anim `idle` & `walk`, generator `tools/generate_test_models.py` (CC0-1.0) |

## Step 4 Verification Checklist (Redmi 9A)
- [ ] Tap `DEBUG` -> `MODEL TEST` -> `LOAD GLB`: status shows `SUCCESS`, metrics (ms, meshes, verts, tris, 12 bones, 2 anims) display on HUD and `NS_PHASE2` logcat, model renders & plays `idle` (`[Unverified]`).
- [ ] Tap `ANIM CLIP` to switch `idle` <-> `walk`: humanoid visibly switches between breathing idle and walking gait (`[Unverified]`).
- [ ] Tap `+ COUNT` / `- COUNT` across `1 -> 5 -> 10 -> 20` for GLB: record exact FPS at each count and note where FPS drops below `30` (`[Unverified]`).
- [ ] Tap `LOAD IQM`: status shows `SUCCESS`, metrics display on HUD and `NS_PHASE2` logcat, model renders & plays both `idle` and `walk` (`[Unverified]`).
- [ ] Tap `+ COUNT` / `- COUNT` across `1 -> 5 -> 10 -> 20` for IQM: record exact FPS at each count and note where FPS drops below `30` (`[Unverified]`).
- [ ] Capture `adb logcat -s NS_PHASE2 raylib` output if either format fails or drops frames unexpectedly (`[Unverified]`).

