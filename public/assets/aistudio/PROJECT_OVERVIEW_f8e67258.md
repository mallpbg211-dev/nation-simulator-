# Project Overview

## Vision
A nation-management game where governing is physical as well as statistical: the player can open the dashboard, or walk into a ministry, a market, a port or a protest in the same session. Management depth and open-world presence must reinforce each other. A dashboard-only design is a failure of this vision.

## Design Pillars
1. **Dual-scale play**: strategic view (country) and ground view (third-person city).
2. **Consequence visibility**: policy changes become visible in streets, prices, queues, buildings and NPC dialogue.
3. **Data-driven world**: countries, events, buildings and laws are data files, not engine code.
4. **Honest hardware scope**: every feature is designed against the Redmi 9A budget (`PERFORMANCE_GUIDELINES.md`).
5. **Incremental delivery**: each phase yields an installable build.

## Scope Model (resolves the "whole world vs. 2 GB RAM" tension)

| Tier | Meaning | Content |
|---|---|---|
| Tier A (explorable) | Full 3D city/region, NPC routines, construction | Few countries at launch; one explorable city each |
| Tier B (strategic) | Full simulation of economy, politics, diplomacy; no walkable map | All other playable countries |
| Tier C (background) | Statistical AI nations used for diplomacy and trade | Remaining countries |

Initial target (provisional): vertical slice with 1 Tier A country; v1.0 with 3 to 5 Tier A countries. All countries are playable at least as Tier B. Exact counts are open decision U-10.

## In Scope
Country selection, third-person exploration, government and cabinet, budget and economy, city building, citizens and NPCs, public opinion and peaceful demonstrations, diplomacy, strategic (non-tactical) defense, events, environment, time/weather, local saves.

## Out of Scope (v1.0)
Online multiplayer, real-time tactical combat, first-person combat, VR, iOS, 64-bit-only builds, WebView UI, cloud saves, user mods (revisit post-release).

## Content Sensitivity
Real countries are used. Leaders are generated or generic role-holders, not depictions of real persons. Protests are peaceful only. Conflicts are abstract strategic events without graphic violence.

## Success Criteria
- Installable landscape APK runs on a physical Redmi 9A.
- Stable ~30 FPS in the explorable city (target, to be verified).
- A full in-game year can be simulated with save/load round-trip.
- A new country can be added by data files only.

## Assumptions
See `PROJECT_DECISIONS.md`, section Open Questions.
