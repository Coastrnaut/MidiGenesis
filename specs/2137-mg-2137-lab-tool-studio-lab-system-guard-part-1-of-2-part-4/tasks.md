# Tasks: A renamed lab output field fails its reader's contract test

**Input**: design documents in `specs/2137-mg-2137-lab-tool-studio-lab-system-guard-part-1-of-2-part-4/`

**Tests**: the feature is a test; the planted renames prove that it can fail.

## Phase 1: Setup

- [ ] T001 Write the contract rows from the readers e04, e09, e11 and e63 in tests/cli/studio/lab/contracts/lab-outputs.tsv
  (FR-001; columns output, field, kind, reader as in data-model.md)

## Phase 2: User Story 1 - A rename is caught before a reader breaks (P1)

**Goal**: every listed field is present in a new output, and every planted rename is refused.

**Independent test**: `backlog.cap_0511d.ac01_contract_test_refuses_renamed_field`

- [ ] T002 [US1] Read the list, make the four outputs in process and check the rows in
  tests/cli/studio/lab/check/lab_output_contract_check.cpp (FR-002, FR-003, FR-007)
- [ ] T003 [US1] Plant a rename and another kind of value per field, and one added field, in the same program (FR-004, FR-005)
- [ ] T004 [US1] Register the program and the test in tests/core/CMakeLists.txt

## Phase 3: User Story 2 - The contract stays what the reader reads (P2)

**Goal**: a row that its reader does not name is refused.

**Independent test**: a planted row with a made-up field name in the same program.

- [ ] T005 [US2] Check that each reader names the field, and plant a row it does not name, in
  tests/cli/studio/lab/check/lab_output_contract_check.cpp (FR-006)

## Phase 4: Polish

- [ ] T006 Build and run the test; rename a field in src/evolution/lab_commands.cpp, see it fail, restore the file, and record
  both runs in quickstart.md (SC-003, SC-004)
- [ ] T007 Add the governance rows a new test needs (tests/governance/gate_core_step/core-step-dropped-tests.tsv and, when
  asked for, tests/r6/end_user_paths/honesty-reasons.json)

## Dependencies

T001 before T002; T002 before T003, T004 and T005; T006 and T007 last. Nothing runs in parallel: one program.

## Implementation Strategy

User Story 1 alone is the acceptance text; User Story 2 keeps the list honest. Both ship together.
