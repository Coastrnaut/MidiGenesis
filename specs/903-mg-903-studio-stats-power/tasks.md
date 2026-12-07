# Tasks: `studio stats power` (MG-903)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/stats-power.md, quickstart.md
**Tests**: requested by the spec (FR-007, FR-008, FR-011; SC-001..SC-004)

Pipelined start: T001-T003 may be drafted before G7a lands; no build or commit of code that needs G7a symbols until
`git merge main` brings MG-898..902 in.

## Phase 1: Setup

- [x] T001 Declare the MG-903 block in include/midigenesis/analysis/experiment_stats.h: powerSign, powerMcnemar (n, p_b, p_c, alpha, alternative), powerTost, wilsonHalfwidth, newcombeHalfwidth, spearmanHalfwidth, retrodesign, designEffect, effectiveN, wilcoxonCritical, nForPower(fn, target, nMax) (nullopt where stats.py gives None), sizeEntry(text, reps, seed, searches) -> Json, freezeProblem(sizing) -> optional string, entryUnitsField(fileText, id) and normalizeEntryId

## Phase 2: Foundational

- [x] T002 Implement src/analysis/experiment_stats_power.cpp statement by statement after stats.py (research D1 gauss through PyRandom, D2 PyInt comb to float with the overflow text, D3 hand matchers with Python `\b` and the Unicode word-letter ranges, D4 number parsing, D5 whitespace and ASCII lower, D6 `.3f`, D7 entry_texts and the field pattern), add it to the mg_core sources and reconfigure the Ninja preset
- [x] T003 [P] Add mode `power` to tests/r6/stats/r7/r7_stats_check.cpp (every case of tests/r6/stats/power_reference.json within its tolerance as test_power.py checks it, plus hand-pinned values: retrodesign(0.2, 0.1), power_tost(20, 0.5), wilson_halfwidth(30, 0.5), design_effect(17, 0.3), effective_n(50, 17, 0.3)) and register core.r7_stats_power in tests/core/CMakeLists.txt over tests/r6/stats

## Phase 3: User Story 2 - design form (P1)

- [x] T004 [US2] Add src/cli/studio_stats_power.cpp with `stats power`: closed params per data-model.md (`design` object with `test` in wilcoxon|sign|mcnemar|tost|binomial_less|binomial_mde|wilson_halfwidth|newcombe_halfwidth|spearman_halfwidth|retrodesign|design_effect|effective_n and only that test's arguments; `reps` "integer >= 1, default 10000"; `seed` "integer >= 0, default 20261203"; `search` boolean only for wilcoxon, sign, mcnemar), bare-number rows as {"value": x}, n_for_power/mde searches (n_max 1000 simulated, 2000 McNemar, mde null for McNemar), overrides for reps and seed, result mg.stats.power/1 (nullable result keys freeze_problem, n_for_power, mde and null row fields named in the output schema description under "Keys outside the schema subset", MG-898..902 single-type schema rule), catalog record with executed examples; register it from addStatsCommands in src/cli/studio_stats.cpp
- [x] T005 [US2] Grow tests/r6/runner/test_stats_parity.py with the design form: every power_reference.json case and synthetic designs of every test (edge values: effect 0, n below the Wilcoxon critical range, spearman n 3, retrodesign effect 0 and negative, McNemar p_b + p_c = 0, binomial_mde n 0), searches on for one wilcoxon and one mcnemar design, exact comparison and a planted perturbation

## Phase 4: User Story 1 - entry and units forms (P1)

- [x] T006 [US1] Add the entry and units forms to src/cli/studio_stats_power.cpp (`entry` with the E-NN normalization and stats.py messages, `experiments` "default docs/lab/round6/experiments-r6.md", `units_text`, `searches` "boolean, default true"; exactly one form) and map --entry and --experiments in src/cli/studio_core.cpp
- [x] T007 [US1] Grow tests/r6/runner/test_stats_parity.py with size_entry over every entry of docs/lab/round6/experiments-r6.md (searches off, sizing and freeze_problem compared field by field), two sized entries with searches on, and hand-built units texts (precision-only with and without half-width, census, no n, default alpha, cluster size with and without ICC, McNemar without rates, no d, non-ASCII text next to a pattern)

## Phase 5: User Story 3 - refusals (P2)

- [x] T008 [US3] Add tests/r6/stats/r7/cases/power.txt and data/power-entries.md (two hand-built entries) with captured cases for each form and refusals (no form, two forms, unknown test, n 1.5, effect null, unknown design argument, reps 0, seed -1, search with tost, `--entry E-x`, `--entry E99`, unreadable experiments file), write captures from the real host (-DWRITE=ON), add power to the cli.r7_stats_ foreach in tests/cli/CMakeLists.txt

## Phase 6: Polish

- [x] T009 Regenerate docs/lab/reference/cli/command-catalog.md, the action audit and the scripts/experiments/studio.py client through their generators
- [x] T010 Write specs/903-mg-903-studio-stats-power/equivalence-log.md (FR-013: stats.py function -> `studio stats power` form -> proving test, path-map rows proposed for research)
- [x] T011 Build Release and run core.r7_stats_power, cli.r7_stats_power, governance.r6_stats_power and governance.r6_stats_parity through the build token; confirm `git diff main -- scripts/experiments/stats.py scripts/experiments/freeze.py` is empty (FR-012); time one entry with searches (SC-003, under 30 s)

## Dependencies

T001 -> T002 -> T003 and T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011.

## Parallel examples

T003 (reference check) beside T004 (command); T010 can be drafted during T008.

## Implementation strategy

MVP: library plus the reference check, then the design form (US2), then entry sizing (US1) with the parity over every
entry, then refusals and captures (US3).

## Analysis (speckit-analyze 2026-12-07)

| id | severity | finding | fix |
|---|---|---|---|
| A1 | MEDIUM | G7a (on main 3b357b5b3) set a single-type schema rule; T004 did not say where the nullable result keys (freeze_problem, n_for_power, mde, null row fields) go | T004 names them in the output schema description under "Keys outside the schema subset" |
| A2 | LOW | spec.md lists FR-013 before FR-012 | left as is (ids unchanged; order has no meaning) |

Coverage: FR-001 T004, T006; FR-002 T006-T007; FR-003 T006-T007; FR-004 T004-T005; FR-005 T004-T005; FR-006 T002-T003;
FR-007 T003; FR-008 T005, T007; FR-009 T008; FR-010 T004, T008; FR-011 T004, T008, T009; FR-012 T011; FR-013 T010;
SC-001 T003; SC-002 T005, T007; SC-003 T011; SC-004 T011. No constitution conflict (Qt-free core, offline, no copied
music), no duplication, no unresolved placeholder. 13 requirements, 4 success criteria, 11 tasks, coverage 100%,
critical issues 0.

## Implementation (speckit-implement 2026-12-07)

All tasks done on feat/mg-903-905-stats-parity-2 (slot-5). Results: core.r7_stats_power OK (57 stats.py pins, 20
power_reference cases, 93 checks); cli.r7_stats_power OK (54 host runs, both hosts); governance.r6_stats_power and
governance.r6_stats_parity OK (1060 stats power values equal to stats.py). Lead decisions (reversible): Python
ZeroDivisionError cases (retrodesign se 0, power_tost sd 0, effective_n design effect 0) give exit 1
`studio.stats.oracle_error` like stats.py's McNemar OverflowError; the captured units text uses "," instead of ";"
because stats_cli.cmake splits case fields as CMake lists; test_stats_parity.py decodes studio output as UTF-8 so the
non-ASCII entry texts compare equal.

## Converge (speckit-converge 2026-12-07)

Assessed spec FR-001..FR-013 and SC-001..SC-004 against the code: every requirement has its code and test; no new
tasks appended. stats.py and freeze.py unchanged against main.
