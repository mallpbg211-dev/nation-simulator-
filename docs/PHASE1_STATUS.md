# Phase 1 Status & Verification Checklist

Status: **Verified on CI (2026-12-19 02:35 UTC) and Redmi 9A**.

## Toolchain (Verified by CI Run 2026-12-19 02:35 UTC)

| Component | Version / Value | Status |
|---|---|---|
| JDK | 17 (Temurin) | Verified (CI 2026-12-19 02:35 UTC) |
| Android Gradle Plugin (AGP) | `8.6.1` | Verified (CI 2026-12-19 02:35 UTC) |
| Gradle | `8.7` | Verified (CI 2026-12-19 02:35 UTC) |
| Compile / Target SDK | API `34` (`platforms;android-34`, `build-tools;34.0.0`) | Verified (CI 2026-12-19 02:35 UTC) |
| Min SDK | API `21` | Verified (CI 2026-12-19 02:35 UTC) |
| Android NDK | `26.1.10909125` (r26) | Verified (CI 2026-12-19 02:35 UTC) |
| CMake | `3.22.1` | Verified (CI 2026-12-19 02:35 UTC) |
| raylib | Tag `5.5` via CMake `FetchContent` (`PLATFORM=Android`, `OPENGL_VERSION=ES 2.0`) | Verified (CI 2026-12-19 02:35 UTC) |
| ABI | `armeabi-v7a` only (`lib/armeabi-v7a/libmain.so`, 1.395.208 byte) | Verified (CI 2026-12-19 02:35 UTC) |

## Code Inspection Notes from Upstream `raylib 5.5`
- `rcore_android.c` defines `android_main(struct android_app *app)` and invokes `extern int main(int argc, char *argv[])`, and `cmake/LibraryConfigurations.cmake` appends `android_native_app_glue.c` to `raylib` when `PLATFORM=Android`.
- `main` (`libmain.so`) links `-Wl,-u,ANativeActivity_onCreate` so `NativeActivity` locates `ANativeActivity_onCreate`.
- `InitWindow(1600, 720, ...)` ensures `width > height` so `rcore_android.c` configures landscape orientation (`ACONFIGURATION_ORIENTATION_LAND`) in sync with `android:screenOrientation="sensorLandscape"`.
- `utils.c` (`SaveFileText` / `LoadFileText`) routes relative filenames on Android through `android_fopen`, writing to `internalDataPath` after `InitWindow()`.

## Phase 1 Acceptance Checklist
- [x] Host unit tests for `ns::core` (`tests/test_app_state.cpp`) compiled with strict flags (`-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror -fno-exceptions -fno-rtti`) and passed.
- [x] GitHub Actions `.github/workflows/android-build.yml` passed from a clean checkout (run CI `2026-12-19 02:35 UTC`).
- [x] `app-debug.apk` ABI check passed: `lib/armeabi-v7a/libmain.so` (1.395.208 byte), no `arm64-v8a` / `x86` / `x86_64` libs (run CI `2026-12-19 02:35 UTC`).
- [x] Installed and launched on Xiaomi Redmi 9A (Android 10, API 29, PowerVR GE8320) in landscape with rotating 3D cube and FPS counter.
- [x] Device rotation never enters portrait.
- [x] File write/read test (`phase1_rw_test.txt`) reported `PASS` on Redmi 9A.
- [x] Pause/resume transitions verified on Redmi 9A without crash.
