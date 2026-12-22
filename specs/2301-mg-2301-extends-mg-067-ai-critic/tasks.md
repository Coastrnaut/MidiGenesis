# Tasks: Keep intentional exception bars in the critique loop (MG-2301)

**Input**: Design documents from `specs/2301-mg-2301-extends-mg-067-ai-critic/`

**Tests**: requested (backlog.r8_028.ac01, _refusals, _planted).

## Phase 1: Setup

- [ ] T001 Keep RESUME.md in the spec folder while the id is in progress

## Phase 2: Foundational

- [ ] T002 Add `struct CritiqueException { int bar = 1; int bars = 1; std::string reason; }` (bar "1-based, >= 1", bars ">= 1", reason "1..200 bytes"), `std::vector<CritiqueException> exceptions` ("0..16") to CritiqueLoopConfig and CritiqueRoundRecord in include/midigenesis/orchestration/durable_critique.h, with a comment naming MG-2301 and the contract
- [ ] T003 Serialise `exceptions` in critiqueRoundToJson only when non-empty and read it in critiqueRoundFromJson when present, in src/orchestration/durable_critique.cpp

## Phase 3: User Story 1 - The loop leaves a bar the person marked as intentional (P1)

**Independent test**: `backlog.r8_028.ac01` passes.

- [ ] T004 [US1] In DurableCritiqueLoop::run (src/orchestration/durable_critique.cpp): before a measured round is kept, compare per track the notes starting in [barToTick(bar - 1), barToTick(bar - 1 + bars)) of the base and of the would-be kept version; on any difference record the round with kept false, reason `keeps intentional exception bars <a>-<b> (<reason>); ` + the round's reason, no candidate, the current version unchanged and stagnation counted; every record carries config.exceptions
- [ ] T005 [US1] Write tests/core_standalone/critique_exception_check.cpp mode `keep`: MG-374's MGL fixture; run without exceptions, find the first kept round's changed bar from its candidate against the base; run a second loop (new task) with an exception on that bar: no kept candidate differs from the base in that bar (independent oracle), round 1 is not kept and its reason names the bars and reason, every record lists the exception; an interrupted run (1 round, then resumed) equals the uninterrupted one on content; the no-exception records serialise without `exceptions` and round-trip; print the OK line

## Phase 4: User Story 2 - Invalid exceptions are refused (P1)

**Independent test**: `backlog.r8_028.ac01_refusals` passes.

- [ ] T006 [US2] Validate exceptions in run before any write (bar < 1, bars < 1, past `score.totalBars()`, reason empty or > 200 bytes, more than 16) and refuse a resume whose exceptions differ from the first recorded round's, all with `orch.critique.options`, in src/orchestration/durable_critique.cpp
- [ ] T007 [US2] Mode `refusals` in tests/core_standalone/critique_exception_check.cpp: 6 invalid configurations plus a changed-exceptions resume; each refused with `orch.critique.options`, event count unchanged; print the OK line

## Phase 5: User Story 3 - The check catches the old behaviour (P2)

**Independent test**: `backlog.r8_028.ac01_planted` passes.

- [ ] T008 [US3] Mode `planted`: apply the same bar oracle to the kept candidates of the run without exceptions (the passed MG-374 behaviour) with the exception the keep mode uses; it must report the bar changed; print the OK line
- [ ] T009 Register program `critique_exception_check` (mg_core) and the three tests with their OK lines and TIMEOUT 300 in tests/workspace/CMakeLists.txt after core.durable_critique_standalone

## Phase 6: Polish

- [ ] T010 Add the three test names to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted)
- [ ] T011 Build mg_core_tests and run `^(backlog\.r8_028\.|core\.durable_critique_standalone$|governance\.(gate_core_step_dropped_list|r6_test_honesty)$)`
- [ ] T012 Delete RESUME.md and commit

## Dependencies

T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009 → T010 → T011 → T012 (two files; sequential).

## Implementation Strategy

MVP is US1; US2 and US3 prove the refusals and the check.
