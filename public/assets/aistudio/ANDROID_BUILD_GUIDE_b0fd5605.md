# Android Build Guide (ARMv7 / armeabi-v7a)

> **Verification status:** Documentation written without access to a build environment. Every version and command marked **[Unverified]** MUST be confirmed by an actual build, then updated with the evidence (log link or CI run). Never present an unverified command as working.

## Toolchain (pin versions once verified)

| Component | Proposed | Status |
|---|---|---|
| JDK | 17 (Temurin) | [Unverified] |
| Android SDK platform | API 34 (compile/target; Redmi 9A runs Android 10, API 29, so runtime-test on API 29) | [Unverified] |
| minSdk | 21 (NDK minimum for armeabi-v7a is API 21) | [Unverified] |
| Android NDK | r26 or r27 series (armeabi-v7a still supported) | [Unverified] |
| CMake | 3.22+ via SDK manager | [Unverified] |
| Gradle / AGP | A matching pair chosen from the official compatibility table | [Unverified] |
| raylib | 5.x release tag, pinned as a git submodule or FetchContent with tag | [Unverified] |

## Project Layout

```text
android/
  app/
    build.gradle(.kts)
    src/main/AndroidManifest.xml
    src/main/cpp/ -> CMake entry (points to ../../../../CMakeLists.txt)
    src/main/res/
  build.gradle(.kts), settings.gradle(.kts), gradle.properties
CMakeLists.txt        # builds libmain.so (native activity) with raylib
third_party/raylib/   # pinned
```

## Native Application Model
Native activity with `android_native_app_glue` as used by raylib's Android support (`PLATFORM=Android`). **[Unverified]** exact CMake option names; confirm against the pinned raylib's `CMakeOptions.txt`, `src/CMakeLists.txt` and `projects/` examples before writing the CMake file. No Java/Kotlin UI and no WebView.

## Manifest Requirements

```xml
<activity android:name="android.app.NativeActivity"
          android:screenOrientation="sensorLandscape"
          android:configChanges="orientation|screenSize|keyboardHidden|smallestScreenSize|screenLayout|density|uiMode"
          android:exported="true">
  <meta-data android:name="android.app.lib_name" android:value="main"/>
  <intent-filter>
    <action android:name="android.intent.action.MAIN"/>
    <category android:name="android.intent.category.LAUNCHER"/>
  </intent-filter>
</activity>
<uses-feature android:glEsVersion="0x00020000" android:required="true"/>
```
`sensorLandscape` allows both landscape directions and never portrait. If `landscape` is preferred, record the decision in `PROJECT_DECISIONS.md`.

## ABI Restriction
In Gradle: `ndk { abiFilters "armeabi-v7a" }`. CMake argument: `-DANDROID_ABI=armeabi-v7a`. Other ABIs are intentionally excluded (the Redmi 9A is the only target). Add arm64-v8a only by a recorded decision.

## Build Commands
Commands below are standard Gradle/ADB usage; the project-specific parts still need verification.

```bash
cd android
./gradlew assembleDebug        # [Unverified for this project] output: app/build/outputs/apk/debug/
adb devices
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb logcat -s <your_log_tag>   # runtime logs
```

## Phase 1 Acceptance (build pipeline)
- [ ] Debug APK builds locally and in CI from a clean checkout.
- [ ] APK contains only `lib/armeabi-v7a/` native libs (verify with `unzip -l`).
- [ ] Installs and launches on a physical Redmi 9A, landscape, showing a colored screen and a rotating 3D cube.
- [ ] Rotating the device never shows portrait.
- [ ] Pause/resume (home button and back) does not crash.
- [ ] Evidence recorded: build log, `adb logcat` excerpt, device photo/screen recording.

## Signing
Debug keystore for development. Release keystore stored as CI secrets (never committed). See `GITHUB_ACTIONS_BUILD.md`.

## Assets on Android
Packaged in APK `assets/`; raylib's Android file I/O reads them via the asset manager. Writable data uses internal storage (`SAVE_AND_DATA_SYSTEM.md`). **[Unverified]** raylib's Android path behavior for writing files; test in Phase 1.

## Troubleshooting Log
Maintain a table (error, cause, fix, evidence) at the bottom of this file as issues are solved. Currently empty.
