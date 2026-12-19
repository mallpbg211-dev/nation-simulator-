# Economy System

All formulas below are **provisional starting models** for implementation and tuning; they are intentionally simple to be cheap on a 2 GB device.

## Tick Model
| Tick | Interval | Work |
|---|---|---|
| Daily | 1 game day | Cash flow, prices drift, events check |
| Monthly | 30 game days | GDP update, taxes, budget execution, inflation, trade |
| Yearly | 360 game days | Reports, long-term trends, demographic shift |
Fixed-step, deterministic given the same seed and inputs (needed for save/load and tests).

## Core State (per country)

```text
Economy { gdp, gdp_growth, population, employment_rate, inflation, interest_rate,
          sectors[agri, industry, services, energy, ...]{output, workers, productivity},
          budget{revenue_by_tax[], spending_by_ministry[], deficit}, debt, reserves,
          prices[good_id], trade{exports[], imports[], balance}, currency_index }
```

## Taxes
Income, corporate, VAT/sales, tariff, resource royalties, property. Revenue = rate x base x compliance. Compliance falls with corruption and unpopular rates. Laffer-style penalty: base shrinks when rate exceeds a country-specific optimum.

## Budget
Annual budget proposed by Finance, passed by parliament (`GOVERNMENT_SYSTEM.md`). Spending lines per ministry. Underfunded ministries lose efficiency. Deficit increases debt; interest = debt x rate.

## Growth (initial model)
`growth = base + investment_effect + productivity_trend - tax_drag - instability_penalty + trade_effect`
Sector output follows workers x productivity x infrastructure_modifier. Infrastructure comes from `CITY_BUILDER_SYSTEM.md` indices (power, transport, water).

## Inflation and Interest
`inflation += demand_pressure + money_supply_effect + supply_shock - central_bank_tightening`
The central bank adjusts the rate toward its inflation target at a speed set by its independence. High inflation lowers cohort satisfaction.

## Prices and Markets
Goods set: food, fuel, housing, consumer goods, services (small, data-defined). Local price shown in markets (ground view) comes from the national price index adjusted per district. No per-item order books.

## Trade
Bilateral trade flows driven by relation score, tariffs, distance class and sector complementarity (`POLITICS_AND_DIPLOMACY.md`). Sanctions and treaties modify flows. Computed per country pair monthly; Tier C nations simplified.

## Resources
Natural resources from `EVENTS_AND_SIMULATION.md` (environment) feed energy and industry sectors. Extraction raises output and environmental damage.

## Unemployment and Income
Employment derived from sector demand and labor force. Income classes (cohorts) drive satisfaction and tax base.

## Debt and Crisis
Debt/GDP, interest burden, reserves. Crisis triggers: default risk, currency run, recession. Responses: austerity, IMF-like bailout event (data), default (severe penalties).

## Performance Rules
- No per-citizen economic calculation; use cohorts.
- Monthly tick budgeted at most ~6 ms on the device and may be spread across frames.
- Use fixed-point or float consistently; determinism across ARMv7 and host tests must be verified (U-14).

## Tuning
All coefficients live in `data/economy/*.json`, never in code.
