# Project Decisions and Constraints

## Fixed Decisions (change only with explicit authorization)

| ID | Decision | Notes |
|---|---|---|
| D-01 | Project name: NATION SIMULATOR | |
| D-02 | Language: C++ (C++17) | |
| D-03 | Framework: raylib | Pinned version 5.5 verified on Android ARMv7 |
| D-04 | Graphics: realistic-style 3D on OpenGL ES 2.0 baseline | "Realistic" scoped in `ENGINE_AND_RENDERING.md` |
| D-05 | Native Android APK, no WebView | |
| D-06 | ABI: armeabi-v7a only | |
| D-07 | Target device: Xiaomi Redmi 9A (2 GB, PowerVR GE8320) | |
| D-08 | Landscape only for all screens | Manifest `sensorLandscape` |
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
| P-10 | Runtime JSON parser: `cJSON v1.7.18` (MIT License) | Playable slice / Phase 3 |
| P-11 | Playable data root: `assets/data/countries/` + `assets/data/time_config.json` | Phase 3 |
| P-12 | Data-driven time speeds: `Jeda (0x)`, `1x`, `2x`, `3x` in `assets/data/time_config.json` (`0.08 s/game_hour`) | Playable slice / Phase 4 |

## Open Questions / Unresolved Assumptions (Resolved & Remaining)

| ID | Question | Status / Outcome |
|---|---|---|
| U-01 | Toolchain versions for ARMv7 | Resolved: AGP 8.6.1, Gradle 8.7, NDK 26.1.10909125, CMake 3.22.1, raylib 5.5 |
| U-07 | Model skinning & IQM black color in raylib ES2 | GLB 20 instances ~52 FPS on Redmi 9A; IQM black root cause found (`LoadIQM` clears `MATERIAL_MAP_DIFFUSE.texture.id=0` on empty material + missing `IQM_COLOR`) and fixed via `IQM_COLOR` + diffuse fallback texture [Unverified visual on Redmi 9A] |
| U-17 | JSON parser choice | Resolved: `cJSON v1.7.18` (`third_party/cjson`, MIT License, pure C89, `-fno-exceptions` safe) |

## Decision Log
| Date | Decision | Reason | Alternatives | Impact |
|---|---|---|---|---|
| (Phase 0) | Documentation foundation v0.1 created | Start of project | n/a | All docs |
| 2026-12-19 | Pilih `cJSON v1.7.18` (MIT) sebagai pustaka parser JSON (U-17) | Pure C89 (2 file), tanpa C++ exceptions/RTTI, jejak RAM kecil di Redmi 9A ARMv7, dan mudah divalidasi per schema | `nlohmann/json` (berat untuk kompilasi/template), parser buatan sendiri (ditolak) | Modul `ns_country` + unit test validator & target `cjson` di CMake |
| 2026-12-19 | Simpan data negara & konfigurasi waktu di `assets/data/countries/` dan `assets/data/time_config.json` | Gradle sudah mengemas folder `assets/` ke dalam APK dan `LoadFileData` (`AAssetManager`) membacanya langsung di Android | Path terpisah `data/` di luar `assets/` | Sinkron antara host test (`assets/data`) dan APK Android (`data/...`) |
| 2026-12-19 | Kecepatan waktu (`Jeda / 0x`, `1x`, `2x`, `3x`) didefinisikan dari data `assets/data/time_config.json` | Menghindari konstanta kecepatan hardcoded di engine dan memudahkan tuning untuk irisan yang bisa dimainkan | Hardcode `1x/3x/10x` di kode | UI top bar dan simulasi membaca daftar kecepatan dari data |
| 2026-12-19 | Gunakan `GLB` sementara untuk Langkah 2 (kota & presiden + ≤10 NPC), sambil menunggu uji model berat & IQM | Uji sementara di Redmi 9A menunjukkan GLB berhasil dimuat dan 20 instance beranimasi berjalan ~52 FPS | Menunggu tes IQM sebelum mulai Langkah 1 | Langkah 1 tetap bebas model 3D; Langkah 2 memakai GLB setelah tes model berat |
| 2026-12-19 | Urutan irisan yang bisa dimainkan: Langkah 1 (Data & Pilih Negara) → Langkah 2 (Kota jadi + Presiden + ≤10 NPC) → Langkah 3 (Waktu + HUD) → Langkah 4 (Landmark + Layar Keputusan) → Langkah 5 (End-to-End & QA) | Memastikan kota + anggaran draw call/triangle/CPU skinning diukur di perangkat sebelum sistem waktu/keputusan penuh | Waktu & HUD sebelum kota | Ketergantungan modul `country → world → npc → government → ui` tetap searah |
| 2026-12-19 | Set `real_seconds_per_game_hour = 0.08` dan eksternalitas semua koefisien ekonomi/UU ke `simulation_config.json` | Membuat 1 bulan permainan selesai ~19 detik pada kecepatan `3x` sehingga dampak keputusan bulanan dapat langsung diuji di HUD | Nilai awal 60 detik/jam (1 bulan terlalu lama untuk irisan yang bisa dimainkan) | `country_loader.cpp` mengizinkan rentang `[0.01..3600.0]`; semua angka ditandai fiktif |
| 2026-12-19 | Gabungkan geometri kota statis menjadi 2 model mesh (tanah/jalan/trotoar & blok bangunan) serta pakai `president.glb` + `npc.glb` | Menjaga total draw call jauh di bawah batas 150 dan triangle < 100k di PowerVR GE8320, sekaligus memastikan warna karakter & NPC tampil cerah (bukan hitam) | Draw cube per bangunan (~60+ draw call) atau memakai IQM sebelum diverifikasi ulang | Anggaran frame tetap ~30-45 draw call & ~3,5k-5k triangle di scene kota |
| 2026-12-19 | Gunakan format simpanan biner `NSIM` v1 dengan CRC32 header+payload dan penulisan atomik `.tmp` → `fsync` → `.bak` → rename | Melindungi data simpanan dari korupsi saat aplikasi ditutup paksa atau kehabisan baterai sesuai `SAVE_AND_DATA_SYSTEM.md` | JSON polos tanpa checksum / tulis langsung menimpa file utama | `ns_save` bebas raylib, diuji di host dengan simulasi korupsi `.sav` & fallback `.bak` |

## Rule
Contradictions between documents are bugs: resolve by updating the document that is wrong and recording the decision here.
