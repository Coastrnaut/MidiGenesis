# Tasks: `studio stats adjust` and `studio stats bootstrap` (MG-902)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/stats-adjust.md, contracts/stats-bootstrap.md, quickstart.md
**Tests**: requested by the spec (FR-008..FR-010, FR-013; SC-001..SC-006)

## Phase 1: Setup

- [X] T001 Declare holm(cells, alpha), bh(cells, q), adjustFamilies(registry, raw) and bcaCi(units, stat, resamples, seed, level, clusters*, effect) in include/midigenesis/analysis/experiment_stats.h

## Phase 2: Foundational

- [X] T002 Implement src/analysis/experiment_stats_adjust.cpp statement by statement after stats.py (research D1 Holm/BH order of operations, D2 adjust_families sorted family ids and prefix filtering, D3 bca_ci with pymath::pow, pySum, int/int share, the stats.py reason texts) and reconfigure the Ninja preset so the glob picks it up

## Phase 3: User Story 2 - Holm and BH over a list, reference fixtures (P1)

US2 runs first: the reference files must pass before the registry form (US1) uses the same functions.

- [X] T003 [US2] Add modes `adjust` and `bootstrap` to tests/r6/stats/r7/r7_stats_check.cpp: REFERENCE_CALLS of holm, bh_fdr (adjusted_p list, rejected count), percentile_bootstrap_ci and cluster_bootstrap_ci (`_row_interval`), method ids checked against validatedMethods()
- [X] T004 [US2] Register core.r7_stats_adjust and core.r7_stats_bootstrap in tests/core/CMakeLists.txt over tests/r6/stats/reference

## Phase 4: User Story 1 - registry form (P1)

- [X] T005 [US1] Add `stats adjust` to src/cli/studio_stats.cpp: closed params per data-model.md (registry form: `registry` string path, `p` path or object {key: number or null}; list form: `correction` holm|bh, `p` list of numbers or null, `ids` "list of strings, same length as p", `alpha`/`q` "number in (0, 1), default 0.05"); registry validation (families object, kind confirmatory|exploratory, string correction, members list of strings or string member_prefix, alpha/q in (0, 1)); files read, never written; unreadable files exit 2 studio.usage.data; result mg.stats.adjust/1 {schema, form, families | rows}; catalog record with executed examples
- [X] T006 [US1] Map --registry, --p and --correction in src/cli/studio_core.cpp's stats option block (string values kept as strings)
- [X] T007 [P] [US1] Add tests/r6/stats/r7/data/adjust-registry.json (two confirmatory families, one with a member missing from the p file, one exploratory family with prefix `x.`) and data/adjust-p.json (null p, clamped p 1.2, a key outside every family)

## Phase 5: User Story 3 - bootstrap command and draw order (P1)

- [X] T008 [US3] Add `stats bootstrap` to src/cli/studio_stats.cpp: method percentile|cluster|bca, units "list of finite numbers", clusters "list of lists of finite numbers", statistic mean|median, effect string default "statistic", resamples "integer >= 1, default 10000", seed "integer >= 0, default 20261203", level "(0, 1), default 0.95"; result mg.stats.bootstrap/1 {schema, method, statistic, row, overrides}; catalog record with executed examples; map --statistic in src/cli/studio_core.cpp
- [X] T009 [US3] Extend tests/r6/stats/r7/make_pins.py with a `bca` pin (stats.bca_ci over the percentile fixture with the recording RandomStream, first 1,000 indices), regenerate tests/r6/stats/r7/pins/draw_order.json (existing pins unchanged in value), and make the draw_order mode of tests/r6/stats/r7/r7_stats_check.cpp record indices through DrawRecordScope inside percentileBootstrapCi, clusterBootstrapCi and bcaCi as well as the raw draws
- [X] T010 [US3] Grow tests/r6/runner/test_stats_parity.py with adjust and bootstrap: every reference case of holm, bh_fdr, percentile_bootstrap_ci and cluster_bootstrap_ci through the commands plus synthetic cases (not-run members, ties, clamped p, prefix filtering, empty list, one-item units and clusters, empty inner clusters, BCa on units and clusters, BCa one-sided reason, fewer than 2 units, median statistic, level 0.9, resamples/seed overrides), exact field comparison, a planted perturbation, and the registry bytes compared before and after

## Phase 6: User Story 4 - refusals (P2)

- [X] T011 [US4] Add tests/r6/stats/r7/cases/adjust.txt and cases/bootstrap.txt (captured: registry form, list holm with ids, list bh with q, empty list; percentile, cluster median, bca units, bca clusters, bca reason, no units; refusals: both forms, no form, boolean p, string p, ids length, bad kind, members not strings, alpha 1.5, unknown correction, unknown method, unknown statistic, percentile with clusters, non-finite value, unreadable registry), make tests/r6/stats/r7/stats_cli.cmake compare the registry bytes before and after the adjust group (FR-004), write captures from the real host (-DWRITE=ON; condition 9 key presence) and add adjust and bootstrap to the cli.r7_stats_ foreach in tests/cli/CMakeLists.txt

## Phase 7: Polish

- [X] T012 Regenerate docs/lab/reference/cli/command-catalog.md, the studio action audit and the scripts/experiments/studio.py client api block through their generators
- [X] T013 Build Release; run core.r7_stats_adjust, core.r7_stats_bootstrap, core.r7_stats_draw_order, cli.r7_stats_adjust, cli.r7_stats_bootstrap and governance.r6_stats_parity through the build token; confirm `git diff main -- scripts/experiments/stats.py` is empty (FR-015); time one bootstrap call with 10,000 resamples over 200 units (SC-005, under 10 s)

## Dependencies

T001 -> T002 -> (T003 -> T004) -> (T005, T006, T007) and (T008, T009) -> T010 -> T011 -> T012 -> T013.

## Parallel examples

T007 (data files) can be written beside T005; T009's make_pins change is independent of T008's command.

## Implementation strategy

MVP: library plus reference checks (US2); then the registry form (US1) and bootstrap with draw order (US3); then
refusals and captures (US4).

## Analysis (speckit-analyze 2026-12-07)

| id | severity | finding | fix |
|---|---|---|---|
| F1 | MEDIUM | SC-006 names cli.r7_stats_bootstrap, the plan's acceptance regex names only cli.r7_stats_adjust | kept the extra test (a superset of the plan's list); T011 registers both |
| F2 | LOW | `--method` for bootstrap needs no new mapping (studio_core maps `method` for every command) | T008 maps only --statistic |
| F3 | LOW | FR-009's permutation pin already exists (MG-898); only the BCa pin is new | T009 says so |

Coverage: FR-001 T005-T006; FR-002 T005, T010; FR-003 T003, T005; FR-004 T005, T010, T011; FR-005/006 T008; FR-007
T010; FR-008 T003-T004; FR-009 T009; FR-010 T010; FR-011 T005, T008, T011; FR-012 T005, T008, T012; FR-013 T011;
FR-014 T008; FR-015 T002, T013; SC-001 T004; SC-002 T010; SC-003 T009; SC-004 T010-T011; SC-005 T013; SC-006 T013.
No constitution conflict (Qt-free core, Python only as oracle and pins generator), no duplication, no placeholder.
15 requirements, 6 success criteria, 13 tasks, coverage 100%, ambiguity 0, critical 0.
