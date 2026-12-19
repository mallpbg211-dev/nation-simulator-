# Coding Standards (C++)

## Language and Build
- C++17 (compatible with the pinned NDK clang). No compiler extensions in game code.
- Warnings: `-Wall -Wextra -Wpedantic -Wshadow -Wconversion` (review noisy ones), warnings as errors in CI after Phase 1 stabilizes.
- Exceptions and RTTI disabled (`-fno-exceptions -fno-rtti`) unless a dependency requires them (record exception).
- 32-bit awareness: use fixed-width types (`uint32_t`), `size_t` carefully, avoid assuming 64-bit pointers or `long` sizes, beware of struct alignment in file formats.

## raylib Usage Rule
raylib headers may be included only in `platform`, `graphics`, `input`, `camera`, `animation`, `ui` (and `raymath` in math helpers). Simulation modules use `core` types so they compile in the host test build. A thin `graphics` API wraps drawing; gameplay calls it, not raylib directly.

## Naming
| Item | Style | Example |
|---|---|---|
| Files | snake_case | `budget_system.cpp` |
| Types | PascalCase | `BudgetSystem` |
| Functions | snake_case | `apply_policy()` |
| Variables | snake_case | `tax_rate` |
| Members | trailing underscore for private | `state_` |
| Constants | `k` + PascalCase | `kMaxChunks` |
| Enums | `enum class`, PascalCase values | `Tier::A` |
| Namespaces | lowercase, per module | `ns::economy` |
| Macros | UPPER_CASE, avoid | `NS_ASSERT` |

## Structure
- One header + one source per class/system; headers self-contained with `#pragma once`.
- Module public headers in `src/<module>/include/` or top-level `<module>.h`; internal headers private.
- Include order: own header, project headers, third-party, standard library.
- No `using namespace` in headers. No cyclic dependencies; follow layering in `TECHNICAL_ARCHITECTURE.md`.
- Files <= ~600 lines; functions <= ~60 lines as a guideline.

## Memory and Performance
- Prefer value types, `std::array`, fixed-capacity vectors, arenas, pools in hot paths.
- No allocation, `std::string` creation, or `std::function` in per-frame loops.
- Ownership: `std::unique_ptr` for owning pointers; raw pointers and references are non-owning; avoid `shared_ptr` in simulation.
- Use IDs (indices) instead of pointers in saved or cross-module data.
- Const-correctness; pass large types by const reference.

## Data and Determinism
- Simulation uses the seeded RNG from `core` only (`rand()` forbidden).
- Floating-point order of operations must not depend on container iteration order (use sorted or index order).
- All tunables in data, not literals (magic numbers need a named constant and comment).

## Error Handling and Logging
Return `Result`/status codes; log with levels (`LOG_E/W/I/D`) via `core` logging (maps to logcat on Android). Never silently ignore failures from file or data loading.

## Comments and Docs
Comment the why, not the what. Public APIs get a short doc comment with units (meters, days). Architectural changes update the relevant doc in the same commit.

## Formatting and Tooling
`.clang-format` (LLVM-based, 4-space indent, 100 columns), `.editorconfig`, clang-tidy profile optional in CI.

## Git and Review
Small commits, imperative messages (`economy: add VAT compliance model`), one feature per branch/PR, PR checklist from `AI_DEVELOPMENT_RULES.md`. No generated or binary build artifacts in Git.

## Testing Requirements
New simulation code requires unit tests; new data schemas require validator updates; bug fixes add regression tests.
