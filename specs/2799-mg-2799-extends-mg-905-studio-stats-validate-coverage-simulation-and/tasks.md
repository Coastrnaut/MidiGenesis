# Tasks: stats.py retirement tied to per-entry parity coverage (MG-2799)

**Input**: Design documents from `specs/2799-mg-2799-extends-mg-905-studio-stats-validate-coverage-simulation-and/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/stats-entry-parity.md, quickstart.md
**Tests**: requested by the spec (SC-001, SC-002): `backlog.r8_526.ac01` (planted), `backlog.r8_526.ac02` (real tree).
**Organization**: by user story; both stories share one check source, so their tasks run in order.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [x] T001 Confirm the read-only inputs: scripts/experiments/validated_methods.json (`methods`, 20 ids), tests/oracles/stats_methods/parity/cases.json (`"method"` values), tests/governance/repo_structure/stats_oracle_coverage.tsv (parity column), tools/evidence/entries/e*.cpp

## Phase 2: Foundational

- [x] T002 Create tools/repo_check/checks/stats_entry_parity.cpp with the input reading of plan §Design step 1 (an unreadable input prints `ERROR cannot read <file>`, exit 2) and the per-entry trace (ids named as a quoted string; uncovered = ids without a parity case, exact names, no alias); register it with MG_REPO_CHECK as `stats-entry-parity`

## Phase 3: User Story 1 - stats.py cannot be retired early (P1) [AC-1]

**Goal**: the retirement guard. **Independent test**: `ctest -R "^backlog\.r8_526\.ac01$"`.

- [x] T003 [US1] In tools/repo_check/checks/stats_entry_parity.cpp report `retired-early` when scripts/experiments/stats.py is absent and not "every method covered" (no validated id without a case, no oracle row with parity `-`, no entry naming an uncovered id); print `every method covered: yes|no` and one `UNCOVERED <id>: <entries or ->` line per id without a case
- [x] T004 [US1] Planted self-test cases in tools/repo_check/checks/stats_entry_parity.cpp: open gaps with stats.py kept pass with "no"; stats.py absent with an uncovered entry id, with an open oracle row, and with an unused id without a case each fail `retired-early`; all covered with stats.py absent passes with "yes"
- [x] T005 [US1] Register backlog.r8_526.ac01 (`--self-test`, PASS_REGULAR_EXPRESSION `stats-entry-parity self-test: OK`) in tests/repo_check/batches/mg-2799.cmake

## Phase 4: User Story 2 - each entry's migration names its parity gaps (P1) [AC-2]

**Goal**: the per-entry record. **Independent test**: `ctest -R "^backlog\.r8_526\.ac0[12]$"`.

- [x] T006 [US2] In tools/repo_check/checks/stats_entry_parity.cpp compare tests/governance/repo_structure/stats_entry_parity.tsv with the computed rows: entry = "`E` + the digits of the file stem `e<digits>.cpp`", methods "sorted, joined with `;`; never empty", uncovered "sorted, joined with `;`; `-` when none"; defects entry-record (also for fewer than three cells), entry-unknown, entry-stale, entry-duplicate
- [x] T007 [US2] Planted self-test cases in tools/repo_check/checks/stats_entry_parity.cpp for entry-record (row hides an uncovered id), entry-unknown, entry-stale, entry-duplicate and the unreadable input (exit 2)
- [x] T008 [US2] Write tests/governance/repo_structure/stats_entry_parity.tsv from the measured tree (28 entries; uncovered kendall_tau_b E11, permutation_test E03/E39/E43, tost E02/E17)
- [x] T009 [US2] Register backlog.r8_526.ac02 (PASS_REGULAR_EXPRESSION `stats entry parity: OK`) in tests/repo_check/batches/mg-2799.cmake

## Phase 5: Polish & Cross-Cutting

- [x] T010 [P] Add `stats-entry-parity` (sorted) to tests/governance/repo_structure/repo_check_subcommands.txt
- [x] T011 [P] Add sorted rows for backlog.r8_526.ac01 and backlog.r8_526.ac02 to tests/governance/gate_core_step/core-step-dropped-tests.tsv (CRLF kept)
- [x] T012 Re-run `cmake --preset windows-msvc-ninja`, build `mg_repo_check` through the build token, run `^backlog\.r8_526\.ac0[12]$` and `^governance\.(r8_repo_check_subcommands|r8_stats_oracle_coverage.*|interface_index|r6_test_honesty|gate_core_step_dropped_list)$` through the test token; record results below
- [x] T013 Confirm no file under scripts/experiments is changed or removed (FR-006): `git diff --stat main -- scripts/experiments` is empty

## Dependencies & Execution Order

T001 -> T002 -> US1 (T003 -> T004 -> T005) -> US2 (T006 -> T007 -> T008 -> T009) -> T010, T011 [parallel] -> T012 -> T013.
US2 depends on T002 only for the shared source; it could precede US1 but shares the file, so tasks run in order.

## Implementation Strategy

MVP is US1 (the retirement guard, AC-1). US2 (per-entry record, AC-2) completes the ledger acceptance. No Python is
retired: the real tree prints "every method covered: no".

## Evidence (2026-12-21, branch merged with main at f0470e149f)

- Targeted run through the test token, log build/s6-tc-t3.log: 22/22 passed (the feature tests, the MG-2149 and
  MG-3064 tests, evidence.r8_sources_*, governance.interface_index, r6_test_honesty, gate_core_step_dropped_list,
  r8_repo_check_subcommands, cmake_script_policy, r8_stats_oracle_coverage and its self-test).
- speckit-converge on this tasks.md: converged, no findings.
