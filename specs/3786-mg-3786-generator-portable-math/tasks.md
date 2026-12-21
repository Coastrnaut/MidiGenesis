# Tasks: The same plan gives the same song on every system

**Input**: Design documents from `specs/3786-mg-3786-generator-portable-math/`

**Tests**: asked for by the spec (FR-003, FR-004) and the acceptance text of the ledger.

## Phase 1: Setup

- [ ] T001 Write the table program (check and write) in `tests/core_standalone/note_table_check.cpp` and register
  `backlog.cap_0504.ac02_generator_output_identical_across_libm` in `tests/core/CMakeLists.txt`
- [ ] T002 Write `tests/fixtures/portable_math/note_table_v1.tsv` with the build before the change (FR-005)

## Phase 2: Foundational

- [ ] T003 Write the reference values `tests/fixtures/portable_math/reference_exp.txt` and extend
  `tests/core_standalone/portable_math_check.cpp` with accuracy, special values and pins
- [ ] T004 Add `exp`, `exp2` and `pow` to `src/core/portable_math.cpp` and `include/midigenesis/core/portable_math.h` (FR-002: "relative error MUST be
  at most 2.3e-16 for the exponential and 1e-14 for the other two")

## Phase 3: User Story 1 - The same song everywhere (P1)

**Goal**: no generator takes a value from the system's library. **Independent test**:
`backlog.cap_0504.ac02_generator_output_identical_across_libm`.

- [ ] T005 [P] [US1] Replace the calls in `src/generators/catalog.cpp`, `melodic_expectation.cpp`, `performance_curves.cpp`,
  `performance_edit.cpp`, `engines/math_engines.cpp` and `engines/spectral_mappings.cpp` (FR-001)
- [ ] T006 [P] [US1] Replace the calls in `src/evolution/local_refinement.cpp`, `src/evolution/melody_guards.cpp` and
  `src/midi/smf_doc.cpp` (FR-001)

## Phase 4: User Story 2 - The rule cannot be broken unnoticed (P1)

**Goal**: a new call is refused. **Independent test**: `governance.portable_math_calls_selftest`.

- [ ] T007 [US2] More functions and folders, and their planted cases, in `tools/repo_check/checks/portable_math_calls.cpp` (FR-003)

## Phase 5: User Story 3 - Existing songs stay as they are (P2)

**Goal**: no silent change. **Independent test**: the table of T002 against the changed build.

- [ ] T008 [US3] Compare all rows and list any changed one with its reason in `analysis.md`; run the censuses and golden tests

## Phase 6: Polish

- [ ] T009 Text of `tests/repo_check/batches/mg-1246.cmake`, the pin manifest and the gate's lists of dropped tests
- [ ] T010 Plant one fault per story (a system call that differs in the last digits, a removed row, a forbidden call) and record the results in
  `specs/3786-mg-3786-generator-portable-math/analysis.md`

## Dependencies

T001, T002 before T004. T005 and T006 need T004. T007 passes only after T005 and T006. T008 last but for the polish.

## Parallel example

T005 and T006 change different files.

## Implementation strategy

The table comes first, because it is the only witness of the notes before the change.
