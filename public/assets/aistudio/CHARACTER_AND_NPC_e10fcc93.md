# Character and NPC Systems

## Player Character
- Third-person avatar, one base rig shared by all characters (humanoid, <= 40 bones for ES2 CPU skinning budget).
- Customization: gender, skin tone, hair, outfit presets (texture swaps and a few mesh variants).
- States: Idle, Walk, Run, Interact, Drive (post-MVP), Sit.
- Movement: capsule collision against static chunk colliders; walk 1.6 m/s, run 4.0 m/s (tunable).
- Interaction: raycast/proximity prompt, one primary action button.

## Animation Set (minimum)
| Group | Clips |
|---|---|
| Locomotion | idle, walk, run |
| Interaction | talk, open door, point, sit |
| NPC extras | wave, work_loop, wait, protest_stand (peaceful) |
Clips are shared via retargeting-free common skeleton. Loader and format: see `ASSET_PIPELINE.md`.

## NPC Representation Tiers

| Tier | Distance | Representation | Cap (initial) |
|---|---|---|---|
| 0 | 0 to 30 m | Skinned mesh, full animation, dialogue | 20 |
| 1 | 30 to 120 m | Low-poly mesh, 2-state animation or static pose, simple movement | 80 |
| 2 | > 120 m / outside loaded ring | Statistical citizen only | no cap |

Promotion/demotion between tiers happens on chunk and distance thresholds with hysteresis. Pools (`object pooling`) reuse NPC instances; no per-frame allocation.

## Citizen Data Model (Tier 2 is the source of truth)

```text
Citizen { id, age_group, occupation, income_class, district_id, home_id, work_id,
          satisfaction, political_leaning, needs{health,safety,income,housing},
          schedule_id }
```
Individual records exist only for the active Tier A city and only in aggregated cohorts elsewhere (cohort = district x occupation x income x age group). Cohorts are the unit the economy and opinion systems read.

## Routines
Schedule templates (worker, student, retiree, unemployed, shopkeeper) with time-of-day blocks: Home, Commute, Work, Shop, Leisure, Sleep. Tier 0/1 NPCs follow blocks using waypoint paths; Tier 2 only contributes aggregated flows (traffic and crowd density per district).

## Pathfinding
Precomputed waypoint graphs per chunk (sidewalks, crossings). No navmesh generation on device. Path queries limited per frame (budget in `PERFORMANCE_GUIDELINES.md`).

## Dialogue
Template-based with variables from the simulation (for example `{approval_label}`, `{price_bread}`). Strings in localization files. No runtime AI generation on device.

## NPC Roles with Gameplay Hooks
Ministers (advisors), citizens (opinion sampling), officials (reports), foreign diplomats (diplomacy entry), protesters (peaceful demonstration events), workers (visible construction progress).

## Generated Names and Faces
Name pools per country in data files; faces from a small set of texture variants. No real persons.

## Dependencies
`npc` depends on `world`, `animation`, `physics`, `country` (data); reads cohorts from `economy` and `government` via read-only interfaces.
