# AI Development Rules (Google AI Studio and Other AI Assistants)

These rules are mandatory. If a request conflicts with them, stop and ask for explicit authorization instead of proceeding.

## Absolute Rules
1. **Never change C++ or raylib** (language, framework, replacement engines such as Unity, Godot or web stacks) without explicit authorization.
2. **Never change landscape orientation.** No portrait layouts, anywhere.
3. **Never replace the native Android application with a WebView** or hybrid wrapper.
4. **Never silently remove existing features.** Removal requires a note in `FEATURE_TRACKER.md` (`Cut`, reason, date).
5. **Never rewrite working systems without checking dependencies** (see `TECHNICAL_ARCHITECTURE.md` module table).
6. **Always inspect the existing repository before modifying it** (file tree, build files, relevant sources, docs).
7. **Always preserve existing functionality.** Run existing tests before and after.
8. **Always document architectural changes** in the affected docs and `PROJECT_DECISIONS.md`.
9. **Never claim a build succeeded without actual evidence** (log excerpt, CI run link, device result). If you cannot run a build, say so plainly.
10. **Never invent unsupported APIs, flags or build commands.** Check the pinned raylib/NDK sources or official docs; mark unverified items `[Unverified]`.
11. **Work incrementally and test every major feature.**
12. **Prioritize compatibility with the target device** (Redmi 9A, ARMv7, GLES 2.0, 2 GB RAM).

## Workflow for Every Task
1. Read `PROJECT_DECISIONS.md`, the relevant system doc and `FEATURE_TRACKER.md`.
2. Inspect the repo: list files, open the modules to be touched, check CMake and CI.
3. State a short plan: files to change, risks, tests.
4. Implement the smallest viable change.
5. Build and test; capture evidence. If you cannot, label results as untested.
6. Update docs, tracker and change log.
7. Report: what changed, what was verified, what remains.

## Do and Do Not

| Do | Do not |
|---|---|
| Keep simulation code raylib-free | Call raylib from simulation modules |
| Put content in `data/` | Hardcode countries, balance values or strings |
| Use fixed-capacity containers in hot paths | Allocate per frame |
| Respect the draw-call/memory budgets | Add effects needing ES 3.0 without a fallback |
| Add tests for new logic | Skip tests because "it compiles" |
| Ask when requirements are ambiguous | Guess and implement a large feature |
| Keep changes small and reviewable | Reformat or rename unrelated files |

## Phase Gate
Do not begin large-scale world implementation (Phase 3+) before the Android build pipeline is verified (Phase 1 acceptance). Do not implement later-phase systems early unless authorized.

## Honest Reporting Template
```text
Changed: <files>
Built: <yes/no; evidence or "not run">
Tested: <what, where; evidence>
Unverified: <list>
Risks / follow-ups: <list>
```

## Handling Uncertainty
If a raylib function, NDK flag or Gradle option is not certain: look it up in the pinned source or official docs, test it, or mark it `[Unverified]`. Never fabricate version numbers, URLs, or command output.

## Change Log Requirement
Every architectural change appends a dated entry to `PROJECT_DECISIONS.md` (decision, reason, alternatives, impact).

## Prompt Template for Tasks
```text
Task: <goal>
Phase: <N>
Docs to follow: <list>
Constraints: C++/raylib, landscape, ARMv7, GLES2, Redmi 9A
Acceptance: <criteria>
Do not: change unrelated systems, remove features, claim unrun builds
```
