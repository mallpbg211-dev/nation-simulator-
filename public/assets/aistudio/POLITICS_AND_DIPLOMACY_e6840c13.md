# Politics, Diplomacy, Opinion and Strategic Defense

## Public Opinion and Media
- Opinion per cohort on issues (economy, security, health, environment, freedom, corruption). Updated daily from conditions and policies.
- Media outlets (data): reach, bias, credibility. Coverage amplifies or dampens effects of events on opinion, with a delay of 1 to 7 days.
- Player tools: press briefing, media regulation laws (consequences for freedom index and international image).

## Peaceful Demonstrations
- Triggered by cohort grievance exceeding a threshold in a district.
- Ground view: crowds of Tier 0/1 NPCs with `protest_stand` animations and signs, near government buildings or squares. Cap: reuse NPC pool limits.
- Player responses: meet representatives, concede policy, ignore, or issue statements. Violence is not simulated; escalation is expressed as larger crowds, strikes and stability loss.

## International Relations

```text
Relation(A,B) = { score[-100..100], trust, trade_dependency, treaties[], tension, history_events[] }
```
- Score changes from actions, events, treaties, ideology fit, shared threats.
- AI nations (Tier B/C) pursue goals via a simple utility evaluation each month: security, trade, prestige.

## Diplomatic Actions

| Action | Effect | Cost |
|---|---|---|
| Embassy / envoy | Unlocks channel | Budget |
| Trade agreement | Lowers tariffs, boosts trade | Negotiation, concessions |
| Alliance / defense pact | Mutual support in conflicts | Relation threshold |
| Aid / loan | Raises relation, creates dependency | Budget |
| Sanctions / embargo | Cuts trade, lowers target economy | Relation loss, side effects |
| Summit | Chance of multiple deals | Time and prestige |
| Treaty withdrawal | Ends treaty effects | Reputation penalty |

Negotiation UI: offer/ask lists with an acceptance score preview; the AI accepts if score > threshold with noise from the seeded RNG.

## International Organizations
Abstract bodies (trade bloc, security alliance, global forum) defined in data; membership affects tariffs, relations and event access.

## Strategic Defense (non-tactical)
- Model: per country `military_power` composed of manpower, equipment, readiness, technology and budget; domestic `defense_capacity` from `CITY_BUILDER_SYSTEM.md` buildings.
- Player decisions: defense budget, doctrine (defensive, balanced, expeditionary), force posture, procurement programs, alliances.
- Conflict: abstract events `Tension -> Crisis -> Conflict -> Ceasefire/Resolution`. Resolution uses power ratios, alliances, geography class and morale with a bounded random factor. Consequences: economic cost, relation shifts, territory/resource changes, refugee or opinion events.
- Not included: tactical maps, unit control, graphic combat.

## Intelligence and Espionage
Optional abstract actions (post-v1.0).

## Data and Interfaces
- `diplomacy` reads `country`, `economy`; writes relation state; emits events to `events`.
- `defense` reads `economy` (budget), `government` (doctrine laws), `diplomacy` (alliances).

## Assumptions
Relations are symmetric in storage but asymmetric in perception (each side has its own `trust`). Tier C nations use only score and trade.
