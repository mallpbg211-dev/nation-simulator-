# GitHub Actions Build

> **Status: draft, [Unverified].** The workflow has not been run. Action versions, NDK package names and Gradle task names must be confirmed against official documentation and a real CI run. Record the first green run link here.

## Goals
Reproducible clean-checkout builds of the armeabi-v7a APK; artifacts uploaded; host tests and data validation run first.

## Pipeline Stages
```text
checkout (+submodules) -> setup JDK -> setup Android SDK/NDK -> cache -> host tests + data validation
   -> assembleDebug -> verify APK ABI -> upload artifact -> (tag) release signing job
```

## Draft Workflow: `.github/workflows/android-build.yml`

```yaml
name: android-build
on:
  push:
    branches: [ main ]
  pull_request:
  workflow_dispatch:

jobs:
  build:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
        with:
          submodules: recursive
      - uses: actions/setup-java@v4
        with:
          distribution: temurin
          java-version: '17'
      - uses: android-actions/setup-android@v3
      - name: Install SDK packages        # [Unverified] package names/versions
        run: |
          sdkmanager "platforms;android-34" "build-tools;34.0.0" "cmake;3.22.1" "ndk;<PINNED_NDK_VERSION>"
      - uses: actions/cache@v4
        with:
          path: |
            ~/.gradle/caches
            ~/.gradle/wrapper
          key: gradle-${{ hashFiles('android/**/*.gradle*', 'android/gradle/wrapper/gradle-wrapper.properties') }}
      - name: Host tests and data validation   # enabled once tests exist (Phase 3+)
        run: echo "placeholder: cmake -S . -B build-host && ctest"
      - name: Build debug APK
        working-directory: android
        run: ./gradlew assembleDebug
      - name: Verify ABI contents
        run: |
          unzip -l android/app/build/outputs/apk/debug/*.apk | grep "lib/" | tee abi.txt
          ! grep -E "arm64-v8a|x86" abi.txt
      - uses: actions/upload-artifact@v4
        with:
          name: nation-simulator-debug-apk
          path: android/app/build/outputs/apk/debug/*.apk
```
Replace `<PINNED_NDK_VERSION>` with the exact version from `ANDROID_BUILD_GUIDE.md` after verification. Remove the placeholder echo only when real commands exist.

## Release Signing (Phase 9)
- Secrets: `KEYSTORE_BASE64`, `KEYSTORE_PASSWORD`, `KEY_ALIAS`, `KEY_PASSWORD`.
- Decode keystore at job time, build `assembleRelease` (or bundle per U-24), delete the keystore after the job.
- Trigger by tag `v*`. Never print secrets; never commit keystores.

## Caching and Speed
Cache Gradle; consider caching the NDK/SDK directory and raylib build outputs once stable. Keep jobs under ~20 minutes.

## Required Checks for Merge
Build success, host tests, data validation, ABI check, formatting check (after introduced).

## Verification Checklist
- [ ] First run on a clean repository succeeded (link: ____).
- [ ] APK installed from the artifact on a Redmi 9A.
- [ ] ABI check fails when a non-ARMv7 lib is added (test negative case).
- [ ] Pinned versions copied back into `ANDROID_BUILD_GUIDE.md`.

## Troubleshooting Log
Empty until the first failures occur (error, cause, fix, run link).
