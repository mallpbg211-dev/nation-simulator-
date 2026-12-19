# Phase 1 Status & Verification Checklist

Status: **Code & CI scaffolded; Android APK build and Redmi 9A runtime behavior `[Unverified]`**.

## Candidate Toolchain (Pending CI Verification)

| Component | Version / Value | Status |
|---|---|---|
| JDK | 17 (Temurin) | `[Unverified]` (pending CI run) |
| Android Gradle Plugin (AGP) | `8.6.1` | `[Unverified]` (pending CI run) |
| Gradle | `8.7` | `[Unverified]` (pending CI run) |
| Compile / Target SDK | API `34` (`platforms;android-34`, `build-tools;34.0.0`) | `[Unverified]` (pending CI run) |
| Min SDK | API `21` | `[Unverified]` (pending CI run) |
| Android NDK | `26.1.10909125` (r26) | `[Unverified]` (pending CI run) |
| CMake | `3.22.1` | `[Unverified]` (pending CI run) |
| raylib | Tag `5.5` via CMake `FetchContent` (`PLATFORM=Android`, `OPENGL_VERSION=ES 2.0`) | `[Unverified]` (pending CI run) |
| ABI | `armeabi-v7a` only | `[Unverified]` (pending CI ABI check) |

## Code Inspection Notes from Upstream `raylib 5.5`
- `rcore_android.c` defines `android_main(struct android_app *app)` and invokes `extern int main(int argc, char *argv[])`, and `cmake/LibraryConfigurations.cmake` appends `android_native_app_glue.c` to `raylib` when `PLATFORM=Android`.
- `main` (`libmain.so`) links `-Wl,-u,ANativeActivity_onCreate` so `NativeActivity` locates `ANativeActivity_onCreate`.
- `InitWindow(1600, 720, ...)` ensures `width > height` so `rcore_android.c` configures landscape orientation (`ACONFIGURATION_ORIENTATION_LAND`) in sync with `android:screenOrientation="sensorLandscape"`.
- `utils.c` (`SaveFileText` / `LoadFileText`) routes relative filenames on Android through `android_fopen`, writing to `internalDataPath` after `InitWindow()`.

## Phase 1 Acceptance Checklist (Needs Evidence)
- [x] Host unit tests for `ns::core` (`tests/test_app_state.cpp`) compiled with strict flags (`-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror -fno-exceptions -fno-rtti`) and passed.
- [ ] GitHub Actions `.github/workflows/android-build.yml` runs green from a clean checkout (`[Unverified]`).
- [ ] `app-debug.apk` contains `lib/armeabi-v7a/libmain.so` and excludes `arm64-v8a` / `x86` / `x86_64` (`[Unverified]`).
- [ ] Installs and launches on Xiaomi Redmi 9A (Android 10, API 29, PowerVR GE8320) in landscape with rotating 3D cube and FPS counter (`[Unverified]`).
- [ ] Device rotation never enters portrait (`[Unverified]`).
- [ ] File write/read test (`phase1_rw_test.txt`) reports `PASS` on startup and on tap, persisting increment across restarts (`[Unverified]`).
- [ ] Home/Back pause and resume transitions do not crash (`adb logcat -s NS_MAIN NS_PHASE1 NS_PLATFORM raylib`) (`[Unverified]`).
