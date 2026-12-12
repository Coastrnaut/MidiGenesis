# Tasks: MG-1129 Newcombe paired interval, method-8 label and a true method-10 function

**Input**: specs/1129-mg-1129-newcombe-paired-method-10/ (spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md)
**Tests**: requested (FR-003, FR-004, FR-005, FR-008); goldens come first.

## Phase 1: Setup

- [x] T001 Compute the exact goldens (methods 8 and 10, Table III rows and T1 at 90%) with a stand-alone 60-digit script in the session scratchpad (no repo import) and record the derivation in specs/1129-mg-1129-newcombe-paired-method-10/research.md R4

## Phase 2: Foundational

- [x] T002 Refactor the paired body into one shared helper with a `corrected` flag, keeping method 8's operations and output identical, in scripts/experiments/stats.py
- [x] T003 Same shared body in src/analysis/stats/experiment_stats_proportion.cpp; declare `pairedRiskDifferenceM10` in include/midigenesis/analysis/experiment_stats.h

## Phase 3: User Story 1 - true method 10 (P1)

**Independent test**: governance.r6_stats_effects passes the Table III and §36 golden checks for method 10.

- [x] T004 [US1] Add `paired_risk_difference_m10` (method id `newcombe_paired_score_m10`, numerator max(ad - bc - n/2, 0) when ad > bc) in scripts/experiments/stats.py
- [x] T005 [US1] Add `pairedRiskDifferenceM10` in src/analysis/stats/experiment_stats_proportion.cpp (Qt-free)
- [x] T006 [P] [US1] Add a `newcombe_paired` section (Table III printed methods 8 and 10, the 60-digit §36 goldens, T1 at 90%) to tests/r6/stats/effects_reference.json

## Phase 4: User Story 2 - method-8 label, defaults unchanged (P1)

**Independent test**: existing captures and parity suites pass unchanged; no "method 10" on the plain-phi function.

- [x] T007 [US2] Relabel docstring of `paired_risk_difference` and `tost_paired_proportions` as method 8 in scripts/experiments/stats.py
- [x] T008 [P] [US2] Relabel the C++ comments in src/analysis/stats/experiment_stats_proportion.cpp and the header, and the risk_difference description in src/cli/studio_stats.cpp
- [x] T009 [P] [US2] Fix the wording at scripts/experiments/README.md:153 (method 8, plain phi; name `paired_risk_difference_m10`)

## Phase 5: User Story 3 - opt-in method 10 for callers (P2)

**Independent test**: governance.r6_stats_tost and governance.r6_stats_parity pass with `newcombe_method` 10 cases.

- [x] T010 [US3] `tost_paired_proportions(..., newcombe_method=8)`: 10 routes to method 10 with method `newcombe_paired_score_m10_tost`; other values ValueError, in scripts/experiments/stats.py
- [x] T011 [US3] `studio stats proportion` paired form: optional integer `newcombe_method` enum [8, 10], refused with other forms or values, not echoed, in src/cli/studio_stats.cpp (params and schema)
- [x] T012 [P] [US3] Add TOST checks for `newcombe_method` 8/10/refusal in tests/r6/stats/test_tost.py
- [x] T013 [US3] Extend `proportion_expected` and `proportion_cases` with `newcombe_method` 8 and 10 cases (the §36 tables, T1 at 0.9) and refusals; add `paired_risk_difference_m10` to PORTED in tests/r6/runner/test_stats_parity.py

## Phase 6: User Story 4 - tests and the oracle catch a mix-up (P1)

**Independent test**: oracle.stats_methods_contract and governance.r6_stats_parity_native pass; planted swaps fail.

- [x] T014 [US4] Rewrite the paired hand check to compute both phi forms independently and check each function on tables where they differ in tests/r6/stats/test_effects.py (lines 122-133)
- [x] T015 [US4] Oracle: `newcombePairedScore` computes corrected phi (method 10); add `newcombePairedScoreM8`; register `newcombe_paired_score_m8` in tests/oracles/stats_methods/{proportion.h,proportion.cpp,main.cpp}
- [x] T016 [US4] Replace tests/oracles/stats_methods/contract/goldens/newcombe_paired_score.json with the §36 set plus n = 0; move the five former cases, relabelled method 8, plus Table III method-8 anchors to goldens/newcombe_paired_score_m8.json; regenerate planted/newcombe_high.json from the new golden; add planted/newcombe_m8_low.json; rewrite manifest.sha256
- [x] T017 [US4] METHODS 32 -> 33 in tests/oracles/stats_methods/Register.cmake; PROTOCOL.md rows (both methods, product mapping, pairedRiskDifferenceM10 coverage)
- [x] T018 [US4] Parity: existing paired rows -> `newcombe_paired_score_m8`; add proportion entries with `newcombe_method` 10 compared to `newcombe_paired_score` in tests/oracles/stats_methods/parity/cases.json
- [x] T019 [P] [US4] Add the `paired_risk_difference_m10` row and relabel the paired row in tests/governance/r8/stats_oracle_coverage.tsv

## Phase 7: Polish

- [x] T020 Build Release (agent-ninja-release) through the build token and run the targeted tests through the test token: feature tests, `^(governance|docs)\.`, cli/core r7 stats proportion tests
- [x] T021 Planted swap check (local, not committed): plain phi in the method-10 bodies fails the effects test, the oracle contract and both parity tests; record in specs/1129-mg-1129-newcombe-paired-method-10/evidence/planted-swap.md
- [x] T022 Merge origin/round8/integ-next, rerun targeted tests, push the branch (done: round8/mg-1129-newcombe merged into main through gate c-r8-2, efb50edf7; targeted tests rerun 2026-12-11 on feat/mg-1136-1142-kit-daw, not pushed from the slot)

## Dependencies

T001 -> T006, T016. T002 -> T004, T007, T010. T003 -> T005, T011. US1 before US3 and US4. T020 after all code tasks; T021 after T020; T022 last.

## Parallel examples

T006, T008, T009, T012, T019 touch distinct files and can run beside the code tasks.

## Implementation strategy

MVP = US1 + US2 (method-10 function with goldens, label fixed, defaults unchanged); then US4 (oracle and tests), then US3 (caller routing and parity).
