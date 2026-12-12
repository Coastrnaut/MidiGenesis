# Evidence: MG-1231 Diversity archive tested on planted near copies

Branch `feat/mg-1230-1257-ranking-auto` (slot-5), Release build `agent-ninja-release` (Ninja, MSVC), 2026-12-12. Offline/mock only, 0 USD.
Logs (slot build folder, not committed): build/g2-b4.log (build rc=0), build/g2-t4.log (feature tests), build/g2-t5.log (targeted areas).

## Feature tests

- `core.r8_archive_near_copies` Passed: inversion and transposition merges explained as objective-vector closeness with musical similarity below 0.8 (musically distinct); planted keep-both run detected; per-class keep/drop rates; bad options refused (originality.bad_options); planted failures detected 2/2.
- Regression: `catalog.semantic_diversity`, `core.variant_ranking`, ranking suites Passed (build/g2-t1.log).

## Targeted areas

`ctest -R "^(core|cli|governance|docs)\.|studio"` after the final merge of origin/main: see the group report (same run for every feature of the group).
