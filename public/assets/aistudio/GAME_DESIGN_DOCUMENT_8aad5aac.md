# Game Design Document

## Core Loop

```text
Observe (HUD, reports, ground) -> Decide (policy, budget, build, diplomacy)
   -> Simulate (days/months tick) -> Consequences (events, opinion, economy)
   -> Observe ...
```

Session loop (15 to 30 min): start the day, read briefing, take 2 to 4 decisions, optionally walk to a location for a hands-on action, advance time, react to events.

## Player Role
The player is the head of government (title depends on government type) with a physical avatar. Authority is limited by the country's institutions (`GOVERNMENT_SYSTEM.md`).

## Game Modes
| Mode | Description |
|---|---|
| Sandbox | No fixed end; optional goals |
| Scenario | Preset country, start date and objectives (post-v1.0 candidates) |

## Views

| View | Used for | Camera (`INPUT_AND_CAMERA.md`) |
|---|---|---|
| Ground | Exploration, NPC talks, inspections | Third-person orbit |
| City | Construction, zoning, infrastructure | Top-down/tilted RTS |
| Strategic | Country dashboard, ministries, map | Map UI |
| Global | Diplomacy, trade, world events | Globe/flat map UI |

Switching views never reloads the whole world; it swaps camera, UI layer and input scheme.

## Interaction Examples (ground view)
- Walk into a ministry building to open its management screen.
- Inspect a construction site to see progress, cost and workers.
- Talk to a citizen to read a sample of opinion on a policy.
- Visit a market to see actual prices from the economy model.

## Progression and Goals
No XP. Progress is the state of the nation: approval, GDP, stability, relations, infrastructure indices. Optional milestones (for example "balance the budget for 3 years") grant reputation, not power.

## Failure States
Government falls (lost election, no-confidence, coup event only if stability < threshold), bankruptcy default cascade, loss of territory in strategic conflict. Failure offers: continue as opposition (post-v1.0), reload, or new country.

## HUD (landscape, reference 1600x720)

```text
+----------------------------------------------------------------+
| Date/Time/Speed | Budget  Approval  Stability  Alerts   [Menu] |
|                                                                |
| [Joystick]                                       [Action][Run] |
|                  (3D world)                      [Interact]    |
|                                                  [Build/Map]   |
+----------------------------------------------------------------+
```
Rules: top bar height ~7% of screen height; touch targets at least 48 dp; no portrait layout anywhere, including loading and settings.

## Systems Map

| System | Primary doc |
|---|---|
| Countries, world | `WORLD_DESIGN.md` |
| Character, NPC | `CHARACTER_AND_NPC.md` |
| Government | `GOVERNMENT_SYSTEM.md` |
| Economy | `ECONOMY_SYSTEM.md` |
| City building | `CITY_BUILDER_SYSTEM.md` |
| Diplomacy, defense, opinion, media | `POLITICS_AND_DIPLOMACY.md` |
| Events, time, weather, environment | `EVENTS_AND_SIMULATION.md` |
| Save | `SAVE_AND_DATA_SYSTEM.md` |

## Difficulty
Presets change event frequency, AI hostility, economic volatility and starting country strength. They are data (`data/difficulty/*.json`), not code branches.

## Menus and Flow
Splash -> Main Menu -> Country Select -> Loading -> Game. Pause menu: Resume, Save, Load, Settings, Quit. All landscape.

## Open Design Questions
- Term limits and election cadence per government type (U-11).
- How much player control over military is strategic-only (budget, doctrine, deployment orders) vs. none.
