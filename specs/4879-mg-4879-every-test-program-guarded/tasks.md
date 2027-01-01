# Tasks: Every test program is guarded when it is started by hand

**Input**: Design documents from `specs/4879-mg-4879-every-test-program-guarded/`

**Prerequisites**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md),
[contracts/test-program-guard.md](contracts/test-program-guard.md)

**Tests**: each rule has a test and a planted fault that turns it red. A box is ticked only from a build or test log. The build and
the tests run in the shared build.

## Phase 1: Setup

No project setup is needed.

## Phase 2: Foundational

- [ ] T001 Write the rule, the remembered `0` and the report in `tests/support/live_call_start.h` (FR-001, FR-004, FR-009)

## Phase 3: User Story 1 - Any test program is safe to start by hand (P1)

**Goal**: every program of `tests/` outside the runners has the guard before `main()`.

**Independent test**: `core.test_program_guard`.

- [ ] T002 [US1] Apply the rule before `main()` in `tests/support/live_call_start.cpp`, early among start-up objects where the compiler allows it (FR-001, FR-002)
- [ ] T003 [US1] Link it into every program defined under `tests/` except the three runners and `mg_real_run`, at the end of the configure step, in `tests/cmake/MidiGenesisTestPrograms.cmake`, included by `tests/CMakeLists.txt` (FR-006, FR-008)

## Phase 4: User Story 2 - Only a named paid path opens the guard (P1)

**Goal**: `0` is followed for `provider_smoke --key-file FILE` only.

**Independent test**: `core.direct_start_guard`, `test_hybrid_run`.

- [ ] T004 [US2] Use the rule with the command line in `tests/support/mg_headless.h`; `mg_real_run` keeps its variable (FR-003, FR-004)
- [ ] T005 [US2] Let `hybrid_run` with `0` open only the port of its own endpoint on this computer in `tests/tools/hybrid_run.cpp` (FR-005)
- [ ] T006 [P] [US2] Extend `tests/governance/no_live_calls/direct_start.cmake`: `0` without a paid path is on; `0` with `provider_smoke --key-file FILE` is off; the same without `0`, without a file or for another program is on (SC-002)
- [ ] T007 [P] [US2] Start `hybrid_run` as a person does, with and without `0`, against the stand-in server in `tests/qt/test_hybrid_run.cpp`: requests with `0`, none without (SC-004)

## Phase 5: User Story 3 - A new test program cannot be forgotten (P1)

**Goal**: the build's program list is checked.

**Independent test**: `core.test_program_guard` over planted lists and the real one.

- [ ] T008 [US3] Write the program list `<build>/test-programs/<config>.txt` in `tests/cmake/MidiGenesisTestPrograms.cmake`, kinds `test`, `paid`, `product`, `unknown` (FR-007)
- [ ] T009 [US3] Write the check `tests/governance/no_live_calls/test_program_guard.cmake` and register `core.test_program_guard` in `tests/CMakeLists.txt`: four planted lists must fail and name the program, then the real list must pass; a program without the guard's text is never started (FR-007, FR-008, SC-001, SC-003)

## Phase 6: Polish

- [ ] T010 [P] Describe the rule in `docs/guides/build.md` and `docs/guides/ai-composer.md`; point MG-4742's FR-002, FR-004 and contract to the narrower rule for `0` (FR-010)
- [ ] T011 Write the plants `guard-not-linked`, `start-object-idle`, `zero-followed-everywhere`, `hybrid-opens-always` outside the repository in `MidiGenesis-tmp/w-4879/plant.py` (SC-006)
- [x] T012 Configure, and read the program list `<build>/test-programs/Release.txt`: no `unknown`, one `paid` (SC-001)
- [ ] T013 Build in the shared build; run the three tests of `specs/4879-mg-4879-every-test-program-guarded/quickstart.md`; keep the logs in `MidiGenesis-tmp/w-4879/`
- [ ] T014 Show each plant of T011 red with the test that it breaks (SC-003, SC-006)
- [ ] T015 Run the evidence, ledger, oracle, DAW and governance tests that start these programs and list each result that differs from the parent commit (SC-005)

## Dependencies

- T001 before T002, T004 and T005. T003 needs T002. T007 needs T005. T009 needs T003 and T008. T012 needs T003 and T008. T013 to T015 need everything before them.

## Parallel example

T006, T007 and T010 touch different files and can be written together.

## Implementation strategy

User Stories 1 and 3 first (the protection and its check), then User Story 2 (the narrower `0`). All three join together.
