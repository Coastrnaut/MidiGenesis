# Tasks: MG-769 pass record check and owner authority matrix (MG-1000)

**Input**: Design documents from `specs/1000-mg-1000-mg-769-pass-record-check/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Tests**: required by the spec (FR-010 planted self-tests); self-test cases are written before the run logic.

## Phase 1: Setup

- [X] T001 Create tests/governance/r8/ with the typed owner authority matrix tests/governance/r8/authority.json (schema `mg.r8.authority/1`, `x06_closed: false`, `x06_record: ""`, `pm_signoff: ""`, `mg769_successor: ""`; one row per CLAUDE.md freeze-transition rule, Round 8 scope pointer, constitution 2.3.0, steer.md section 10, OD-R8-1..16 and A-H; not-mapped rows (scope `none`, empty effect) for the unresolved D08 codes and the I-R and S-Z proposals)
- [X] T002 Create the CTest batch tests/repo_check/batches/r8-g1.cmake registering governance.r8_freeze_pass, governance.r8_freeze_pass_selftest, governance.r8_authority_matrix, governance.r8_authority_matrix_selftest with their OK pass expressions (contracts/cli.md)

## Phase 2: Foundational

- [X] T003 Shared matrix loader inside each check file (no shared header edit): read `--matrix` (default tests/governance/r8/authority.json), exit 2 with the path when missing or not valid JSON (FR-012)

## Phase 3: User Story 1 - original MG-769 pass only (P1)

Goal: accept the recorded MG-769 pass only on T015-T023, revision, evidence list and the two committed records.
Independent test: governance.r8_freeze_pass and governance.r8_freeze_pass_selftest.

- [X] T004 [US1] Write the self-test cases first in tools/repo_check/checks/freeze_pass.cpp: complete pass accepted; T019 unticked; T021 line missing; freeze-env.json absent; freeze-env.json on disk but not in the tracked list; source_revision null; evidence empty; pending with missing items (exit 0, `not eligible`); blocked; MG-769 absent (exit 2); duplicate MG-769 record; successor `MG-769`; successor not in the ledger; matrix missing (exit 2)
- [X] T005 [US1] Implement `freeze-pass` run logic in tools/repo_check/checks/freeze_pass.cpp per FR-001..FR-004, FR-011 (no process, no network, no out/ read), FR-012 and contracts/cli.md (ticked = `[x]` or `[X]`; tracked = in the `--files` list when given, else on disk)

## Phase 4: User Story 2 - authority by phase (P2)

Goal: typed matrix validated and evaluated before and after X06.
Independent test: governance.r8_authority_matrix and governance.r8_authority_matrix_selftest.

- [X] T006 [US2] Write the self-test cases first in tools/repo_check/checks/authority_matrix.cpp: committed matrix ok for both phases; rc1 rule `applies` before and `closed` after; after-x06 rule `not yet` then `applies`; not-mapped row with effect; not-mapped row with scope; missing source; bad date; unknown scope; unknown status; duplicate id; `x06_closed: true` without `x06_record`; empty `pm_signoff` reported pending with exit 0
- [X] T007 [US2] Implement `authority-matrix` in tools/repo_check/checks/authority_matrix.cpp per FR-005..FR-009, FR-011 and the phase table of data-model.md (`scope` in {rc1, isolated-round8, after-x06, all} for approved rows; `none` only for not-mapped rows; `date` YYYY-MM-DD)

## Phase 5: Polish

- [X] T008 Configure (new globbed files) and build mg_repo_check through the build token; run `ctest -R "^governance\.r8_(freeze_pass|authority_matrix)"` and `^(governance|docs)\.` through the test token (`-j 4 --timeout 900`); record results in this file (evidence per FR-013: the CTest log, passing only on the final OK line)
- [X] T009 Checklist count `grep -c "\- \[ \]" specs/1000-mg-1000-mg-769-pass-record-check/checklists/*.md` prints 0 for every file

## Dependencies

- T001-T003 before both stories; US1 and US2 independent (different files) except that US1 reads the matrix of T001.
- T004 before T005; T006 before T007; T008 after T005 and T007.

## Parallel examples

- T004/T005 beside T006/T007 (different files).

## Implementation strategy

MVP is US1 (OD-R8-4 is the hard rule); US2 follows in the same branch. One build and one targeted test run at the end.

## Results

- 2026-12-09, slot-1 Ninja Release build through the build token; CTest through the test token (`-j 4 --timeout 900`,
  logs C:\GIT\MidiGenesis-tmp\mg-1000-1004-governance\t2.log, t4.log): governance.r8_freeze_pass,
  governance.r8_freeze_pass_selftest, governance.r8_authority_matrix, governance.r8_authority_matrix_selftest passed.
- The `^(governance|docs)\.` run (t2.log) showed governance.r6_repo_check_batch_parity failing because the group's new
  checks had no parity record; fixed by tests/repo_check/parity/r8-g1.json (passes in t4.log). The remaining failures
  of that run are the brief's known failures (r6_ledger_lint, r6_spec_frozen_at_gate, round6_migration, temp_leak) and
  governance.r6_evidence_build_record (build inputs changed after the MG-769 freeze on this Round 8 branch; reported to
  the lead).
