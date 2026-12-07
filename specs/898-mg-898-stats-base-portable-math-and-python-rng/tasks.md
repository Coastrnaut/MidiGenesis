# Tasks: Experiment statistics base (MG-898)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/stats-describe.md
**Tests**: required by the spec (SC-001..SC-005).

## Phase 1: Setup

- [ ] T001 Create tests/r6/stats/r7/ with make_pins.py (oracle generator importing only stats.py, math, random; `--write` writes, default checks) and the pins/ folder

## Phase 2: Foundational

- [ ] T002 Add include/midigenesis/core/python_math.h and src/core/python_math.cpp: Python-equal exp, erfc, log, log1p, sqrt, pow, atanh, tanh, sin, cos (C runtime calls) and lgamma (port of CPython 3.12 m_lgamma, lanczos_sum, m_sinpi)
- [ ] T003 Add include/midigenesis/analysis/experiment_stats.h and src/analysis/experiment_stats_base.cpp: pySum (CPython 3.12 sum rules), plainSum, pyRepr, pyFormatG, the registered constants table, PyRandom (MT19937 init_by_array, random, getrandbits, randbelow, randrange, gauss, sample), draw and cluster-draw routines over mg::RandomStream with an optional index recorder, permutation flip draw

## Phase 3: User Story 1 - Python-equal numbers (P1)

- [ ] T004 [US1] Generate tests/r6/stats/r7/pins/math.json (2,000 args per function from the RandomStream rule), sum.json and repr.json with make_pins.py
- [ ] T005 [US1] Add program r7_stats_portable_math in tests/r6/stats/r7/r7_stats_check.cpp and register core.r7_stats_portable_math in tests/core/CMakeLists.txt (bit equality on MSVC; Track B tolerance with a library-difference count elsewhere)

## Phase 4: User Story 2 - Draw order (P1)

- [ ] T006 [US2] Generate pins/rng.json (seeds 0, 1, 20261203; 10,000 random, getrandbits(32), randbelow(1000), gauss; sample cases) and pins/draw_order.json (percentile and cluster MG-721 fixtures, 20 synthetic non-zero diffs) with make_pins.py
- [ ] T007 [US2] Add programs r7_stats_python_rng and r7_stats_draw_order in tests/r6/stats/r7/r7_stats_check.cpp; register core.r7_stats_python_rng and core.r7_stats_draw_order

## Phase 5: User Story 3 - stats describe (P2)

- [ ] T008 [US3] Add src/cli/studio_stats.cpp with `studio stats describe` (catalog record, result schema mg.stats.describe/1), declare addStatsCommands in src/cli/studio_core.h and call it in src/cli/studio_commands.cpp
- [ ] T009 [US3] Add tests/r6/stats/r7/stats_cli.cmake (both hosts: describe ok, extra word exits 2, real output captured to tests/r6/stats/r7/captures/describe.json and key-presence check against the result schema) and register cli.r7_stats_describe in tests/cli/CMakeLists.txt
- [ ] T010 [US3] Extend tests/r6/runner/test_stats_parity.py: re-derive every pin from stats.py (make_pins check mode) and compare `studio stats describe` constants with stats.py; pass --studio-core from tests/governance/CMakeLists.txt

## Phase 6: User Story 4 - no std distributions (P2)

- [ ] T011 [US4] Add tests/r6/stats/r7/no_std_distributions.cmake (scan src/analysis/experiment_stats* and include/midigenesis/analysis/experiment_stats*; planted mode on a temp copy with std::normal_distribution must fail) and register governance.r7_stats_no_std_distributions

## Phase 7: Polish

- [ ] T012 Regenerate docs/lab/reference/cli/command-catalog.md, the studio action audit and the scripts/experiments/studio.py client api block through their generators
- [ ] T013 Build Release, run the feature regex and the governance/docs suite; record results in the commit

## Dependencies

T001 → T004, T006; T002, T003 → T005, T007, T008; T008 → T009, T010, T012. US1 and US2 are independent once T002/T003 exist.

## Parallel examples

T004 and T006 (pins) can run together; T005 and T011 touch different files.

## Implementation strategy

MVP = US1 + US2 (the base later features need); US3/US4 complete the acceptance.

## Coverage notes (analyze 2026-12-07)

FR-001 T002 T004 T005; FR-002 T003 T004; FR-003 T003 T004; FR-004 T003 T006 T007; FR-005 T003 T006 T007; FR-006 T011;
FR-007 T008 T012; FR-008 T002 T003 (the configure-time mg_core link check and governance.qt_free_core cover the Qt-free
rule); FR-009 T001 T010; FR-010 T013 (stats.py and validated_methods.json untouched in the diff); FR-011 T003 (the
constants table the overrides object compares with; `stats describe` has no overridable parameter, the commands of
MG-899..MG-902 write it); FR-012 T009.
