# Tasks: `studio stats proportion` (MG-900)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/stats-proportion.md, quickstart.md
**Tests**: requested by the spec (FR-007, FR-008, FR-011; SC-001..SC-005)

## Phase 1: Setup

- [X] T001 Add the PyInt big integer (fromU64, add, mulSmall, mul, divSmall, compare, comb, pow2, toDouble, trueDivide) and the proportion API (wilson, clopperPearson, tails, binomialExact, ruleOfThree, mcnemarExact, fisherExact, riskDifference, pairedRiskDifference, mcnemarOddsRatio, powerBinomialLess, binomialMde, pyRound6) to include/midigenesis/analysis/experiment_stats.h

## Phase 2: Foundational

- [X] T002 Implement src/analysis/experiment_stats_int.cpp (research.md D1: half-to-even int-to-float with the "int too large to convert to float" OverflowError, correctly rounded int/int true division)
- [X] T003 Implement src/analysis/experiment_stats_proportion.cpp statement by statement after stats.py (D2 floats, D3 `_tails` order and CPython sum, D4 round(x, 6), D6 Wilson z rules) and reconfigure the Ninja preset so the glob picks both files up

## Phase 3: User Story 2 - reference fixtures (P1)

US2 runs before US1 although both are P1: the command (US1) is only trusted once the library reproduces the
reference files (spec User Story 2 "before anything uses it").

**Goal**: the library reproduces the five reference files. **Independent test**: core.r7_stats_proportion.

- [X] T004 [US2] Add mode `proportion <reference dir>` to tests/r6/stats/r7/r7_stats_check.cpp: the REFERENCE_CALLS of exact_mcnemar, exact_binomial, fisher_exact, rule_of_three and wilson_ci with the `_close` rule and method ids checked against validatedMethods(), plus big-integer cases (comb(100, 50) exact, 2^53 + 1 to float rounds to even, 1/3 of two 100-bit integers correctly rounded, toDouble of 2^1024 raises)
- [X] T005 [US2] Register core.r7_stats_proportion in tests/core/CMakeLists.txt over tests/r6/stats/reference

## Phase 4: User Story 1 - the command (P1)

**Goal**: `studio stats proportion` on both hosts. **Independent test**: cli.r7_stats_proportion and governance parity.

- [X] T006 [US1] Add `stats proportion` to src/cli/studio_stats.cpp: closed params schema per data-model.md ("counts MUST be JSON integers", each count and total at most 10,000, p0 in [0, 1], level, alpha and mde_power in (0, 1), alternative enum two-sided|greater|less, exactly one form, p0/mde_power/alpha single form only), `--data` merge, result mg.stats.proportion/1 per the contract's assembly rules, estimable/reason per form, overrides (POWER_TARGET), refusals exit 2, OverflowError exit 1 studio.stats.oracle_error; catalog record with executed examples
- [X] T007 [US1] Map --p0 in src/cli/studio_core.cpp's stats option block (the other options exist from MG-899)
- [ ] T008 [US1] Grow tests/r6/runner/test_stats_parity.py: every reference case of the five methods (Fisher tables mapped to the independent form) and synthetic cases (n = 0, k = 0, k = n, p0 0.0 and 1.0, n = 200 with 64-bit overflowing coefficients, n = 1,100 overflow error, b = c = 0, c = 0, level 0.9, MDE reached and not, mde_power 0.9 override) built from stats.py and compared field by field, with a planted perturbation

## Phase 5: User Story 3 - refusals and not estimable (P2)

- [X] T009 [US3] Add tests/r6/stats/r7/cases/proportion.txt (captured: single with MDE, single n = 0, single k = 0 rule of three, paired, paired empty, paired c = 0, independent, independent empty arm, level 0.9, overflow error; refusals: k > n, negative cell, boolean count, 3.0 count, two forms, no form, p0 in paired, unknown param, count above 10,000), write captures from the real host (-DWRITE=ON; lead condition 9: every field the parity test and analyses read appears in a real capture) and add `proportion` to the cli.r7_stats_ foreach in tests/cli/CMakeLists.txt

## Phase 6: Polish

- [X] T010 Regenerate docs/lab/reference/cli/command-catalog.md, the studio action audit and the scripts/experiments/studio.py client api block through their generators
- [ ] T011 Build Release; run core.r7_stats_proportion, cli.r7_stats_proportion, governance.r6_stats_parity and governance.r7_stats_no_std_distributions through the build token; confirm `git diff main -- scripts/experiments/stats.py` is empty (FR-012); time one single-form call with MDE at n = 200 (SC-004, under 10 s); record results in the commit

## Dependencies

T001 -> T002 -> T003 -> (T004, T005) and (T006 -> T007 -> T008, T009) -> T010 -> T011.

## Parallel examples

T004 and T006 touch different files once T003 builds; T009's case file can be written while T008 is written.

## Implementation strategy

MVP: big integer plus library plus core.r7_stats_proportion (US2); then the command and parity (US1); then refusals
and captures (US3).

## Analysis (speckit-analyze 2026-12-07)

| id | severity | finding | fix |
|---|---|---|---|
| E1 | MEDIUM | FR-012 "stats.py unchanged" had no task checking it | T011 diffs stats.py against main |
| E2 | LOW | data-model.md lists `overrides` but the contract's assembly rules did not | contract follows data-model.md (FR-013); T006 names overrides |

Coverage: FR-001..FR-013 and SC-001..SC-005 each map to at least one task (FR-001/002/003/004/005/009/010/013 T006-T007;
FR-006 T002-T003, T008; FR-007 T004-T005; FR-008 T008; FR-011 T009; FR-012 T003, T011; SC-001 T005; SC-002 T008;
SC-003 T009; SC-004 T011; SC-005 T011). No constitution conflict, no duplication, no unresolved placeholder.
13 requirements, 5 success criteria, 11 tasks, coverage 100%, critical issues 0.

Task validation (speckit-tasks 2026-12-07): all 11 tasks carry checkbox, sequential id, story label in story phases
only and a file path; US2-before-US1 order stated; condition 9 named in T009.

Re-run (speckit-analyze skill, 2026-12-07, after the speckit-tasks validation): no new finding. FR-009 (integral
floats refused) and FR-001 (unknown `clusters` exits 2) are named in T006/T009; SC-003's key-presence check is the
stats_cli.cmake schema-key pass over the T009 captures. 13 requirements, 5 success criteria, 11 tasks, coverage 100%,
ambiguity 0, duplication 0, critical 0.
