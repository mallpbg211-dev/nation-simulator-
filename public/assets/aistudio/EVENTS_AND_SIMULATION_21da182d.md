# Events, World Simulation, Time and Environment

## Time and Calendar
- Real-time scale (default): 1 game hour = 60 real seconds; 1 game day = 24 min. Speeds: pause, 1x, 3x, 10x (10x only in strategic/city view).
- Calendar: 12 months x 30 days in simulation (display can map to real calendar names; U-15). Start date per country/scenario.
- Day/night: sun direction from time of day; sky color curve; street lights on at night (cheap emissive swap).

## Simulation Loop
```text
frame: input -> fixed sim steps (1/30 s) -> time advance -> tick dispatch -> render
tick dispatch: hourly (local), daily (country), monthly (economy/diplomacy), yearly (reports)
```
Heavy monthly work is queued and sliced across frames (time-sliced jobs, budget `PERFORMANCE_GUIDELINES.md`).

## World Simulation Tiers
| Tier | Simulation |
|---|---|
| A (current city) | Full ground simulation + country systems |
| B | Country systems at national/regional level |
| C | Aggregate: GDP, relations, a few state variables |
Only the player's active city runs ground-level logic.

## Weather
State machine per biome: clear, cloudy, rain, storm, snow, fog, heat/cold waves. Transitions from a seeded Markov table, modified by season. Rendering: fog distance, sky tint, lightweight rain particles (cap). Gameplay: affects construction speed, agriculture, energy demand, mood.

## Natural Resources and Environment
Resource types: fossil fuels, minerals, water, arable land, forests, fisheries, renewables potential. Each region holds reserves and a regeneration rate. Environmental indices: pollution, deforestation, biodiversity, climate vulnerability. Disasters: flood, drought, earthquake, wildfire, epidemic, with probabilities from region profile and mitigation infrastructure.

## Event System

Event definition (data: `data/events/*.json`):

```json
{
  "id": "evt_fuel_price_spike",
  "scope": "country",
  "trigger": { "all": [ {"var":"inflation","op":">","value":8} ], "cooldown_days": 180, "weight": 1.0 },
  "title_key": "evt.fuel.title",
  "body_key": "evt.fuel.body",
  "options": [
    { "id":"subsidy", "effects":[{"target":"budget.deficit","op":"add","value":2.0}] },
    { "id":"ignore",  "effects":[{"target":"approval","op":"add","value":-4}] }
  ]
}
```
- Scopes: global, regional, country, city.
- Triggers: variable conditions, date, chain events, random weighted pools.
- Effects: add/mul/set on whitelisted targets; spawn actions (protest, construction delay).
- Presentation: HUD alert -> popup (landscape) -> optional ground effect (crowd, news NPC).
- Event log is saved; cooldowns and active effects are saved.

## Determinism and RNG
Single seeded RNG stream per subsystem (events, weather, diplomacy), states saved. Required for reproducible tests.

## Limits
Max 3 pending popups; low-priority events go to a news feed. Max active events per country is capped (initial: 12).

## Dependencies
`events` can read all simulation modules via read-only state views and write only through effect targets declared in a whitelist.
