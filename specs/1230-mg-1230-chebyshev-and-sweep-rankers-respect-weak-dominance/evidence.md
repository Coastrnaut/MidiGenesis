# Evidence: MG-1230 Chebyshev and sweep rankers respect weak dominance

Branch `feat/mg-1230-1257-ranking-auto` (slot-5), Release build `agent-ninja-release` (Ninja, MSVC), 2026-12-12. Offline/mock only, 0 USD.
Logs (slot build folder, not committed): build/g2-b4.log (build rc=0), build/g2-t4.log (feature tests), build/g2-t5.log (targeted areas).

## Feature tests

- `core.r8_rank_weak_dominance` Passed: chebyshev ranks A (2-A) first while the old tie-break puts B (1-B) first; sweep A ahead in 5/5 vectors, winner A; chain A, B, E; no-dominance pool keeps C, D; planted failures detected 3/3 (old comparator, old per-vector order, augmented rho=10).
- Regression: `core.r6_chebyshev`, `core.r6_unknown_policy`, `core.r6_objective_conflict`, `test_ranking`, `core.variant_ranking`, `oracle.multiobjective_ranking`, `cli.r6_studio_lab_rank_pools` Passed (build/g2-t1.log, g2-t2.log).

## Targeted areas

`ctest -R "^(core|cli|governance|docs)\.|studio"` after the final merge of origin/main: see the group report (same run for every feature of the group).
