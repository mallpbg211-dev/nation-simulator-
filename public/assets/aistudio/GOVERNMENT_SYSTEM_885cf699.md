# Government System

## Government Types (data-defined)
Presidential republic, parliamentary republic, constitutional monarchy, absolute monarchy, single-party state, and others added through data. A type defines: head of state/government, legislature rules, election cycle, executive power limits, veto rules, and which policy slots exist.

## Institutions

| Institution | Responsibility | Player interaction |
|---|---|---|
| Head of government | Executive decisions | Player role |
| Cabinet | Ministers, each leading a ministry | Appoint, dismiss, set directives |
| Parliament | Passes laws and budget | Propose, negotiate votes |
| Judiciary | Constitutional review | Event-driven; limits laws |
| Civil service | Execution speed and corruption | Reform policies |
| Central bank | Interest rate, inflation target | Independence level set by country data |

## Ministries (default set; data may add/remove)
Finance, Economy/Trade, Interior, Foreign Affairs, Defense, Health, Education, Infrastructure/Transport, Energy and Environment, Justice, Agriculture. Each ministry has: budget line, efficiency (0 to 1), minister traits, policy slots, KPIs.

## Policies and Laws
- Policy: an adjustable setting (e.g., income tax bracket, subsidy level) with `min`, `max`, `step`, `cost`, `implementation_days`.
- Law: a bill needing a parliament vote; effects are data (`effects[]` of `{target, op, value}`).
- Constraints: constitutional flags, budget impact preview shown before confirming.

## Parliament
Seats by party (from data). Each party has ideology vector, loyalty, and issue weights. Vote probability = f(party ideology fit, public opinion, coalition deals, favors). Computation is per-party, not per-member, for performance. Outcomes: pass, amend, reject; rejection can raise tension events.

## Approval and Stability
- `approval` (0 to 100): weighted sum of cohort satisfaction.
- `stability` (0 to 100): protests, unrest events, institutional conflict, economic stress.
- Thresholds trigger events (no-confidence, snap election, unrest) defined in `EVENTS_AND_SIMULATION.md`.

## Elections
Cycle by type. Simulated at party/region level using approval, regional cohorts, and campaign actions. Result changes parliament composition or head-of-government legitimacy.

## Data Model (sketch)

```text
GovernmentState { type_id, head, cabinet[ministry_id -> Minister], parliament{parties[], seats},
                  policies[policy_id -> value], pending_laws[], approval, stability }
```

## Interaction with Other Systems
| Direction | Interface |
|---|---|
| Government -> Economy | Policy values, budget allocations |
| Economy -> Government | Revenue, unemployment, inflation feed approval |
| Government -> Diplomacy | Foreign ministry actions |
| Government -> Defense | Defense budget, doctrine |
| NPC -> Government | Cohort satisfaction |

## Assumptions
Political ideology is modeled in a small number of axes (economic, social, foreign policy; U-13). Corruption is a single scalar per institution in v1.
