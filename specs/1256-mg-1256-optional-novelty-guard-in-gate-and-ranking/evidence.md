# Evidence: MG-1256 Optional novelty guard in gate and ranking

Branch `feat/mg-1230-1257-ranking-auto` (slot-5), Release build `agent-ninja-release` (Ninja, MSVC), 2026-12-12. Offline/mock only, 0 USD.
Logs (slot build folder, not committed): build/g2-b4.log (build rc=0), build/g2-t4.log (feature tests), build/g2-t5.log (targeted areas).

## Feature tests

- `core.r8_auto_novelty_guard` Passed: novelty current 0.04 (looping copy) vs novel 0.256198; guard on pick 0 reason better_novelty with novelty_decided; guard off pick -1 not_better with no novelty keys (planted failure detected); one more satisfied check beats higher novelty (reason better).
- `cli.r8_auto_novelty_guard` Passed: --novelty-guard on/off add novelty_guard, archive rows (novelty number|null, boolean novelty_decided) and selection_decided_by_novelty; absent leaves the result unchanged; maybe exits 2 studio.usage.novelty_guard.
- Regression: `core.r6_auto_select_archive`, `core.r6_auto_select_guard`, `cli.r6_auto_run`, `cli.r6_auto_exit_codes`, `cli.r6_auto_no_promote` Passed (build/g2-t2.log).
- Note: the flag mapping line lives in src/cli/studio/studio_core.cpp (the studio flag table), beside the album --guard mapping.

## Targeted areas

`ctest -R "^(core|cli|governance|docs)\.|studio"` after the final merge of origin/main: see the group report (same run for every feature of the group).
