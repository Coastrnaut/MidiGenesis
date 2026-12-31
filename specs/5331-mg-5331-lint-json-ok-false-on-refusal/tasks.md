---
description: "Task list for MG-5331: the lint's JSON answer says ok false for a plan that is refused"
---

# Tasks: The lint's JSON answer says ok false for a plan that is refused

**Input**: `specs/5331-mg-5331-lint-json-ok-false-on-refusal/` (spec.md, plan.md, research.md, contracts/lint-json.md, quickstart.md)

**Tests**: required and first. **Rule**: a task is ticked only from a build or test log, which its line then names.

## Phase 1: Setup

- [x] T001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.mg_5331.ac01_refused_plans no. 890 Passed) Register `backlog.mg_5331.ac01_refused_plans` and its core-step row in `tests/mcp/CMakeLists.txt` and `tests/governance/gate_core_step/core-step-dropped-tests.tsv`

## Phase 2: Foundational

- [x] T002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.mg_5331.ac01_refused_plans no. 890, backlog.mg_5331.ac02_listed_once no. 891 Passed) Add `checkErrorsNotInLint` and `addCheckErrors` to `include/midigenesis/mgl/lint.h` and `src/mgl/lint.cpp` (FR-001, FR-002, FR-004)

## Phase 3: User Story 1 - A program that reads only `ok` learns that the plan is refused (P1, MVP)

**Goal**: `ok` false and an error finding. **Independent test**: `ctest -R mg_5331`

- [x] T003 [US1] (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-b.md, sha256 edaf57e0d3; gate 38, run 20261231T112840Z, no. 898 Passed) Test in `tests/mcp/mgl_lint_cli_check.cpp`: a patch overlap, an unknown engine, an engine that refuses its register and a conflict with the brief; red at the commit of this test (decision 494: judged by the reader's report reads-494-b.md; no red run seen)
- [x] T004 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.mg_5331.ac01_refused_plans no. 890 Passed) Add the errors of the plan check to the JSON answer in cmdValidate in `src/cli/mgl_cli.cpp` (FR-001, FR-002)
- [x] T005 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.mg_5331.ac02_listed_once no. 891 Passed) Test `ac02_listed_once` in `tests/mcp/mgl_lint_cli_check.cpp`: an error that is already a finding, and one that the check gives twice, is listed once; more errors than the list holds are counted (FR-002)

## Phase 4: User Story 3 - Everything else stays (P1)

**Goal**: exit codes and answers for good plans as before. **Independent test**: `ctest -R "mg_5331|mgl_validate_fix_json"`

- [x] T006 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.mg_5331.ac01_refused_plans no. 890 Passed) In the same test: exit code 5 or 6 for the refused plans, 0 and no error for a good plan (FR-003)
- [x] T007 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.mg_5331.ac01_refused_plans no. 890, backlog.mg_5331.ac02_listed_once no. 891 Passed) Renew `ok`, `errors` and `findings` in `tests/r6/mgl/fixits/golden/unknown-chord.lint.json` and `fixable.lint.json`, and compare these fields of `fixable` in `tests/r6/mgl/fixits/validate_fix_json.cmake`

- [x] T012 [US3] (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-b.md, sha256 edaf57e0d3; gate 38, run 20261231T112840Z, no. 898 and 899 Passed) Plan many_warnings and the cut lists in `tests/mcp/mgl_lint_cli_check.cpp` (FR-006); red at the commit "MG-5331 mend test" (decision 494: judged by the reader's report reads-494-b.md; no red run seen)
- [x] T013 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.mg_5331.ac01_refused_plans no. 890, backlog.mg_5331.ac02_listed_once no. 891 Passed) Severity of the closing line in `src/mgl/diagnostic.cpp`, and its comment in `include/midigenesis/mgl/diagnostic.h` (FR-006)

## Phase 5: User Story 2 - The command and the MCP tool give the same errors (P2)

**Goal**: one list of errors. **Independent test**: `ctest -R "mg_5331|mg4121"`

- [x] T008 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.mg_5331.ac01_refused_plans no. 890 Passed) In the same test: `ok`, `errors` and the error findings equal those of the MCP tool `mgl.lint` for each plan without a brief (SC-002)
- [x] T009 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.mg_5331.ac01_refused_plans no. 890 Passed) Use the two functions in runLint in `src/mcp/tools/mgl_tools.cpp` (FR-004)

## Phase 6: Polish

- [x] T010 [P] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: docs/mgl/README.md:244) Say in `docs/mgl/README.md` what `ok` covers (FR-005)
- [x] T011 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.mg_5331.ac01_refused_plans no. 890, backlog.mg_5331.ac02_listed_once no. 891 Passed) Build the targets of `quickstart.md` and run its test selection green

## Dependencies

T001 and T003 first (red). T002 before T004, T005 and T009. T007 with T004. T012 before T013. T011 last. T010 at any time.

## Implementation strategy

US1 alone cures the fault; US3 keeps the rest as it was; US2 keeps the two answers together from now on.
