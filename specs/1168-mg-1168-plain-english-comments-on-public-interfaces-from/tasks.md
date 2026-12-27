# Tasks: Plain-English comments on public interfaces (MG-1168)

**Input**: specs/1168-mg-1168-plain-english-comments-on-public-interfaces-from/ (spec.md, plan.md, research.md R1-R6, data-model.md, contracts/header-comments-check.md, quickstart.md)

**Tests**: requested (FR-005, FR-007): `governance.header_comments` and `governance.header_comments_negative` with planted fixtures.

**Start condition**: the check and command tables may start now; the comment pass (US1) starts only after MG-1029 and MG-1030 are recorded pass. Builds and tests only through the build token and test pool, `-j 8` below-normal, own PIDs only. Never edit pinned files (FR-006).

## Phase 1: Setup

- [ ] T001 Run the targeted tests of the four tools and the include/ areas before any change and save the result list to specs/1168-mg-1168-plain-english-comments-on-public-interfaces-from/evidence/tests-before.txt (FR-008)
- [ ] T002 [P] Create tests/governance/header_comments/planted/ with: uncommented public function (fails), history-only comment "MG-123 added 2026-12-01" (fails), command without description as a row in planted/commands.tsv (fails), grouped overloads on consecutive lines under one comment (passes), declaration in a `detail` namespace (passes), uncommented declaring macro use (fails) (FR-007)

## Phase 2: Foundational

- [ ] T003 Implement tools/repo_check/checks/header_comments.cpp (`mg_repo_check header-comments`): public scope per FR-001 (struct default public, class default private, `detail`/`internal`/`*_detail` namespaces skipped), comment placement per FR-010, history-only rule per FR-011, pinned listing per FR-006, report lines `<file>:<line>: <verdict>: <kind> <name>`; exit 0/1/2, under 30 s, no regex; add `header-comments` to tests/governance/r8/repo_check_subcommands.txt
- [ ] T004 Write tools/repo_check/header-comments-baseline.txt as `count N` from the first run; the check fails when the count is above N and, once N is 0, on any item (FR-009)
- [ ] T005 Register `governance.header_comments` and `governance.header_comments_negative` in tests/governance/header_comments/header_comments.cmake

## Phase 3: User Story 2 - Every tool command says what it does (P1)

**Independent test**: `--list-commands` rows all have descriptions and match `--help`; the planted command without a description fails.

- [ ] T006 [P] [US2] Move mg_repo_check's command list into one table `{name, description, handler}` in tools/repo_check/main.cpp; print `--help` and `--list-commands` (`name<TAB>description`) from it (FR-012)
- [ ] T007 [P] [US2] Same for mg_ledger in tools/ledger/commands.cpp
- [ ] T008 [P] [US2] Same for mg_evidence in tools/evidence/cli.cpp
- [ ] T009 [P] [US2] Same for job_run in tools/job_run/
- [ ] T010 [US2] Make header_comments.cpp read each built tool's `--list-commands` (`--tools-dir`), or saved rows (`--commands-file`, used by the negative test), and report commands without a description (FR-004, FR-005)

## Phase 4: User Story 1 - Every public declaration says what it does (P1)

**Independent test**: the repository count reaches 0; planted fixtures give their expected verdicts.

- [ ] T011 [US1] Comment include/midigenesis/ subsystem by subsystem (one commit each, lowering the baseline N each time): plain one-line comments, musical intent for musical functions (reviewed by hand), history notes removed from every touched comment (FR-001, FR-003)
- [ ] T012 [US1] When the count reaches 0, set the baseline to `count 0` (FR-009, SC-001)

## Phase 5: User Story 3 - Pinned files stay unchanged (P1)

**Independent test**: 0 changed bytes in the pinned set.

- [ ] T013 [US3] Record sha256 of every pinned file before and after in specs/1168-mg-1168-plain-english-comments-on-public-interfaces-from/evidence/pinned.tsv (SC-003)

## Phase 6: Polish

- [ ] T014 Rerun the targeted tests of T001 into evidence/tests-after.txt and confirm identical results (FR-008); record SC-001..SC-004 in evidence/README.md
- [ ] T015 Targeted tests through the test pool: `governance.header_comments*`, the governance-docs group, the tool suites (ledger, evidence, repo_check, job_run) and the areas whose headers changed

## Dependencies

T001-T002 -> T003-T005 -> US2 (T006-T010) -> US1 (T011-T012, after MG-1029/1030) -> US3 (T013) -> Polish.

## Parallel examples

- T006, T007, T008 and T009 touch different tools. Within T011, separate subsystems can be commented in parallel on disjoint folders.

## Implementation strategy

MVP is the check with its baseline and the tool command tables, which can land before MG-1029/1030. The comment pass then lowers the count to 0, subsystem by subsystem.

## Phase 7: Convergence

- [ ] T016 Implement `mg_repo_check header-comments` with its baseline and planted fixtures, and register governance.header_comments in the gate, per FR-001, FR-002, FR-005..FR-007, FR-009..FR-011 and SC-002, SC-004 (missing)
- [ ] T017 Add the one-field command descriptions to the command tables of mg_ledger, mg_evidence, mg_repo_check and job_run, feeding `--help` and the check, per FR-004 and FR-012 (missing)
- [ ] T018 Write the header comments subsystem by subsystem until the count is 0, leaving pinned files untouched, per FR-001, FR-003, FR-006, FR-008 and SC-001, SC-003 (missing)

## Gate 4c review (2026-12-25)

- T001-T018 stay open: not implemented (converge.md outcome gaps). Checklist second look not done while nothing is built.
