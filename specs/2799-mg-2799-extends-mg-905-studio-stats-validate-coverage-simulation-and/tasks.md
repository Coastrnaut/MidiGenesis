# Tasks: stats-entry-parity (MG-2799)

## Phase 1: Setup

- [x] T001 Keep RESUME.md in the spec folder while open; delete it in the last commit

## Phase 2: User Story 1 and 2 (P1)

- [x] T002 [US1] [US2] Write tools/repo_check/checks/stats_entry_parity.cpp (run + planted self-test, MG_REPO_CHECK registration)
- [x] T003 [US2] Write tests/governance/repo_structure/stats_entry_parity.tsv from the measured tree
- [x] T004 Register backlog.r8_526.ac01 and backlog.r8_526.ac02 in tests/repo_check/batches/mg-2799.cmake; add stats-entry-parity to tests/governance/repo_structure/repo_check_subcommands.txt; core-step rows if dropped

## Phase 3: Polish

- [x] T005 Build mg_repo_check; run `^backlog\.r8_526\.ac0[12]$` and `^governance\.(r8_repo_check_subcommands|interface_index|r6_test_honesty|gate_core_step_dropped_list)$`; record results

## Dependencies

T002 -> T003 -> T004 -> T005.

## Evidence (2026-12-21, after `git merge main` at f0470e149f)

- Log build/s6-tc-t1.log: backlog.r8_526.ac01 (10 planted cases), backlog.r8_526.ac02, governance.r8_repo_check_subcommands,
  governance.r8_stats_oracle_coverage(_selftest) passed.
- Real tree: "stats entry parity: OK (28 entries, 20 methods, 3 without a parity case, 41 oracle functions uncovered;
  every method covered: no)". UNCOVERED kendall_tau_b: E11; permutation_test: E03;E39;E43; tost: E02;E17.
- No Python file removed (FR-006).
