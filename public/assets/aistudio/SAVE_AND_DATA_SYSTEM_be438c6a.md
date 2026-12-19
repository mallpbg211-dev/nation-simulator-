# Save and Data System

## Goals
Local-only, crash-safe, versioned, small, and fast to write on low-end eMMC storage.

## Storage Location
App-private internal storage (no permissions needed). Directory layout:

```text
<internal>/saves/slot_1.sav ... slot_N.sav
<internal>/saves/autosave_0.sav, autosave_1.sav   # rotating
<internal>/saves/slots.index                       # small metadata cache
<internal>/settings.cfg
<internal>/logs/
```
**[Unverified]** how raylib on Android exposes a writable path; verify in Phase 1 with a write/read test (see `ANDROID_BUILD_GUIDE.md`).

## What Is Saved

| Data | Method |
|---|---|
| Time, RNG states, difficulty | Direct |
| Country state (government, economy, diplomacy, defense) | Direct structs |
| World deltas (buildings, roads, projects) | Delta over generated seed |
| NPC/cohort state | Cohorts + key individuals only |
| Events (active, cooldowns, log) | Direct |
| Player (position, appearance, inventory of unlocks) | Direct |
| Other countries | Tier B full state; Tier C aggregate |
Not saved: chunks, meshes, animation state, transient UI.

## File Format

```text
Header { magic "NSIM", format_version u16, game_version, content_hash, timestamp,
         country_id, play_time, payload_size u32, payload_crc32 u32, header_crc32 }
Payload: sections { section_id u16, section_version u16, size u32, bytes... }
```
- Little-endian, explicit field sizes (no raw struct dumps across versions; ARMv7 alignment and padding must not leak into the format).
- Optional compression of payload (U-21, measure first).
- Target size: < 2 MB per save; hard cap 8 MB.

## Writing Safely
1. Serialize to memory buffer.
2. Write `slot_X.sav.tmp`, flush/sync.
3. Rename over `slot_X.sav` (keep previous as `.bak`).
4. Verify CRC on load; on failure fall back to `.bak`, else report an error.
Autosave on: day change (configurable), view change to menu, app pause (`onPause` equivalent). Writing is off the main thread or time-sliced to avoid a frame hitch.

## Versioning and Migration
- `format_version` increments on header/section structural changes; each section has its own version.
- Migration functions `migrate_vN_to_vN+1` per section; tests load committed fixture saves from every released version.
- Unknown newer version: refuse to load with a clear message.
- Data-content changes (new countries) are detected via `content_hash`; missing referenced IDs trigger a safe fallback and a warning.

## Static Data Loading
JSON for authoring (`data/`), converted by a build step to a compact binary pack for runtime (U-17 decides parser; validator in tests). Localization in separate files per language.

## Settings File
Key-value text file: audio, graphics quality, render scale, UI scale, controls layout. Defaults applied for missing keys.

## Security and Privacy
No network, no analytics, no personal data. Saves are not encrypted (tamper checking only by CRC; cheating is not a concern in a single-player game).

## Testing
Round-trip tests on host; corrupted-file tests; power-loss simulation by truncated writes; migration tests; device test of save/load while app is backgrounded.
