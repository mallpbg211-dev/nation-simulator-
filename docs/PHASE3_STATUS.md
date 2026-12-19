# Phase 3 Status — Playable Vertical Slice (Langkah 2 s.d. 5)

**Tanggal:** 2026-12-19  
**Target Perangkat:** Xiaomi Redmi 9A (RAM 2 GB, PowerVR GE8320, OpenGL ES 2.0, `armeabi-v7a`, `sensorLandscape`)

## Ringkasan Cakupan (Langkah 2–5)

1. **Alur Utama Playable Slice (`Mulai Memerintah`):**
   - Layar utama `Pilih Negara` (`IDN`, `NUS`, `VAL`) memiliki tombol `MULAI MEMERINTAH`, `ACAK NAMA`, `MUAT SIMPANAN`, dan `MODE DEBUG`.
   - `Mulai Memerintah` langsung memuat `city.json` negara terpilih dan memunculkan karakter Presiden di depan Istana Presiden.
   - Arena uji Phase 2 tetap dipertahankan utuh, dipindahkan ke tombol `MODE DEBUG` (`TES PHASE 2`).

2. **Kota Data-Driven, 5 Landmark, dan Minimap 2D:**
   - Tiap negara (`IDN`, `NUS`, `VAL`) memiliki tata letak kota di `assets/data/countries/<ID>/cities/capital/city.json` berisi jalan, trotoar, blok bangunan placeholder, 5 landmark berbeda warna (`Istana Presiden`, `Gedung Parlemen`, `Kem. Keuangan`, `Kem. Kesehatan`, `Kem. Pendidikan`) lengkap dengan label 3D-ke-layar dan titik interaksi, serta 10 NPC terang (`guard` + `citizen`).
   - Minimap 2D tampil di pojok kanan atas di bawah tombol `DEBUG`, menampilkan jalan, blok bangunan, landmark berkode warna, NPC, serta arah pandang Presiden.
   - Untuk menjaga anggaran render (`<= 150` draw call, `<= 100.000` triangle), tanah/jalan/trotoar digabung menjadi 1 mesh statis (1 draw call) dan seluruh blok bangunan + atap digabung menjadi 1 mesh statis (1 draw call). Penghitung live draw call & triangle tersedia di panel `DEBUG`.

3. **Karakter Presiden, NPC Terang, dan Penyebab Model IQM Hitam:**
   - Presiden (`assets/models/president.glb`): model humanoid rangka 12 tulang dengan warna vertex (`COLOR_0`) jas biru tua, kemeja putih, dasi merah, pin bendera 3D dinamis di dada kiri mengikuti `flag_colors` negara terpilih, dan animasi `idle` / `walk`.
   - NPC (`assets/models/npc.glb`): model humanoid berwarna netral terang di-tint per NPC warna cerah (`city.json`), divalidasi tidak gelap.
   - **Penyebab Model IQM Hitam pada ES 2.0 (`raylib 5.5` `src/rmodels.c`) & Perbaikan:**
     1. Di `LoadIQM()`, `raylib` memasang material default (tekstur putih 1x1 `id=1`) lalu langsung memanggil `LoadTexture(TextFormat("%s/%s", basePath, material))` meskipun string `material` kosong (`""`), sehingga menimpa `.maps[MATERIAL_MAP_DIFFUSE].texture` dengan `{ id = 0 }`. Pada PowerVR GE8320 (OpenGL ES 2.0), shader default tetap melakukan `texture2D(texture0, ...)` pada texture unit yang tidak terikat sehingga menghasilkan hitam `(0,0,0)`.
     2. Selain itu, `humanoid_test.iqm` sebelumnya tidak menyertakan vertex array `IQM_COLOR` pada jalur ES 2.0 tanpa VAO.
     3. **Perbaikan:** `tools/generate_test_models.py` kini menulis `IQM_COLOR` putih & nama material eksplisit ke `humanoid_test.iqm`, dan C++ (`ensure_model_diffuse_textures`) mengembalikan tekstur putih default bila `texture.id == 0`. *(Verifikasi visual di Redmi 9A masih `[Unverified]`.)*

4. **Simulasi Waktu, HUD Atas, dan 5 Layar Keputusan Landmark:**
   - Seluruh koefisien Laffer pajak, anggaran kementerian, program unggulan, cooldown briefing, bobot voting 3 fraksi parlemen, serta 4 RUU dibaca dari `assets/data/simulation_config.json`.
   - `assets/data/time_config.json` disetel ke `0.08 s/game_hour` agar 1 bulan berjalan ~19 detik pada kecepatan `3x`.
   - Simulasi memakai fixed-step `1/30 s` dan SplitMix64 seeded RNG yang deterministik.
   - Panel `DEBUG` tersembunyi secara default di mode bermain, dan dapat dibuka/tutup lewat tombol `DEBUG`.

5. **Save/Load Tahan Crash (`ns_save`) & Menu Jeda:**
   - Menu Jeda (`JEDA / MENU` di pojok kiri atas): `LANJUT BERMAIN`, `SIMPAN PERMAINAN (SLOT 1)`, dan `KEMBALI KE PILIH NEGARA`.
   - Format biner `NSIM` v1: header 44-byte (magic, `format_version=1`, `game_version`, `content_hash`, timestamp, `payload_size`, `payload_crc32`, `header_crc32`), 4 seksi versi, penulisan atomik `slot_1.sav.tmp` → `fflush` + `fsync` → backup `.sav` → `.sav.bak` → `rename`, dan fallback otomatis ke `.sav.bak` bila `.sav` korup.

## Bukti Host Test (Terkompilasi `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror -fno-exceptions -fno-rtti`)

- `test_app_state` — **PASS**
- `test_input_processor` — **PASS**
- `test_orbit_camera` — **PASS**
- `test_player_controller` — **PASS**
- `test_model_bench_state` — **PASS**
- `test_country_loader` — **PASS**
- `test_city_and_sim` — **PASS** (validasi `simulation_config.json` + 3 `city.json`, tolak NPC hitam/schema salah, kolisi dunia, deteksi 5 landmark, patroli NPC, dampak keputusan + voting deterministik)
- `test_save_system` — **PASS** (round-trip `NSIM` v1, penolakan korupsi payload & versi masa depan, determinisme sim pasca save/load, fallback otomatis `.sav.bak`)

## Status `[Unverified]` (Menunggu CI & Uji Redmi 9A)

- `[Unverified]` Kompilasi CI CMake + NDK 26 untuk `armeabi-v7a` (`libmain.so` & verifikasi aset baru di APK).
- `[Unverified]` Pemuatan aset runtime `models/president.glb`, `models/npc.glb`, `simulation_config.json`, dan `city.json` dari APK Android.
- `[Unverified]` Penampakan visual IQM perbaikan (`IQM_COLOR` + fallback tekstur putih) pada GPU PowerVR GE8320.
- `[Unverified]` Uji `SIMPAN` / `MUAT SIMPANAN` ke `internalDataPath` dan pengukuran FPS + penghitung draw call/triangle aktual di Redmi 9A.
