# Evidence: MG-1257 Anytime record counts regression refusals per iteration

Branch `feat/mg-1230-1257-ranking-auto` (slot-5), Release build `agent-ninja-release` (Ninja, MSVC), 2026-12-12. Offline/mock only, 0 USD.
Logs (slot build folder, not committed): build/g2-b4.log (build rc=0), build/g2-t4.log (feature tests), build/g2-t5.log (targeted areas).

## Feature tests

- `core.r8_auto_regressions_refused` Passed: breaking_repair iterations 0/1/2 record 0/1/1 (equal to the re-check refusals); regressing_repair records 0/0/0; planted failure (points without the key) detected on 6 points.
- `cli.r8_auto_regressions_refused` Passed: `studio auto curve` points 0/1/2 show regressions_refused 0/1/1; a point without the key fails the predicate (planted failure detected).

## Targeted areas

`ctest -R "^(core|cli|governance|docs)\.|studio"` after the final merge of origin/main: see the group report (same run for every feature of the group).
