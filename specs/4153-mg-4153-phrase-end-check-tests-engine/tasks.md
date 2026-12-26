# Tasks: The phrase-end check tests the engine itself (MG-4153)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in this folder. Test-only: the tests are the
feature. Nothing is built or run now (the combined build runs T009).

## Phase 1: Setup

- [X] T001 Create tests/core_standalone/phrase_end_engine_check.cpp with the plan of MG-2714 (C major, two eight-bar sections, LEAD in G3..C6, `I | IV | V | I; CADENCE AUTHENTIC`), seeds 1..5 and the 8 phrase engine ids listed in spec.md §Assumptions

## Phase 2: Foundational

- [X] T002 In tests/core_standalone/phrase_end_engine_check.cpp, a recording wrapper: a copy of the built-in registry with `mg4153_<engine>` added (the engine's info under the new id) that records each input the compiler hands over and returns the real engine's run; compile the plan naming the wrapper and keep the recorded inputs (one per section)
- [X] T003 In the same file, the closed-end reading of spec.md §Key Entities: per recorded input and phrase end, the latest note starting in the cadence chord has a target pitch class and sounds until the end; each verdict names engine, seed, section and end tick, with the reason when it is not closed

## Phase 3: User Story 1 - each phrase engine closes by itself (P1)

**Independent test**: `core.mg4153_phrase_end_engine.direct` and `.planted`.

- [X] T004 [US1] Case `direct`: run each of the 8 engines through the registry on its recorded inputs; 4 of 4 ends closed for each of 5 seeds (SC-001); a failure names the engine, seed and end and is reported to the lead, never loosened
- [X] T005 [US1] Case `planted`: the recorded inputs with the phrase ends removed; for each engine at least one of its 20 ends is not closed (SC-002, FR-004)

## Phase 4: User Story 2 - an engine that ignores the ends is reported (P1)

**Independent test**: `core.mg4153_phrase_end_engine.ignoring`.

- [X] T006 [US2] Case `ignoring`: a test engine registered beside them that receives the phrase ends and plays the same steady notes everywhere (no target on the ends); the direct reading reports its ends not closed (SC-003, FR-003)
- [X] T007 [US2] In the same case, the compiled case (FR-005): the plan compiled with the ignoring engine closes at the 4 ends when its compiled notes are read as MG-2714 reads them, which shows the compiler's closing

## Phase 5: Polish

- [X] T008 Register `core.mg4153_phrase_end_engine.{direct,planted,ignoring}` in tests/generators/CMakeLists.txt after the backlog.r8_441 entries (mg_test_program, link mg_core, mg_apply_flags, PASS_REGULAR_EXPRESSION per case)
- [X] T009 Combined build: run `-R "mg4153|r8_441"` through the test pool and record the log (2026-12-24, slot-6 at c93af93fd8: the five core.mg4153_phrase_end_engine cases and backlog.r8_441.ac02/ac03 Passed, C:/GIT/MidiGenesis-tmp/group-logs/g5/t2.log)

## Dependencies

T001 -> T002 -> T003 -> US1 (T004, T005) and US2 (T006, T007) -> T008 -> T009. All tasks share one test file, so they run in order.

## Strategy

US1 is the fault's fix (the engine is read, not the compiled notes); US2 proves the check sees an ignoring engine.
Both P1, landed together.

## Phase 5: Lead ruling 2026-12-22 (research read, round 2)

- [X] T010 [US3] Spec: which engines (the eight with a phrase-end rule; call_response, antecedent_consequent and question_answer close by their own form), the target rule per cadence type, US3, FR-007, FR-008, SC-004, SC-005 in specs/4153-mg-4153-phrase-end-check-tests-engine/spec.md
- [X] T011 [US3] Case `half` in tests/core_standalone/phrase_end_engine_check.cpp: plan `I | IV | I | V; CADENCE HALF`, expected targets {G, D} from the rule (and the handed-over targets must equal them); planted engine mg4153_tonic (real engine, then the latest note of each cadence chord moved to the nearest C and held) reported at 4 of 4 ends per seed
- [X] T012 [US3] Case `lastbar` in tests/core_standalone/phrase_end_engine_check.cpp: plan `I | IV | I | V I; CADENCE AUTHENTIC`; 8 x 5 close 4 of 4; at least one end closed only by the lengthening of src/generators/phrase_architecture.cpp:546 (planted: the closed note read with the engine's own duration)
- [X] T013 Register `half` and `lastbar` in the core.mg4153_phrase_end_engine foreach in tests/generators/CMakeLists.txt
- [X] T014 Build and run with T009 (`-R "mg4153|r8_441"`)

## Phase 6: Lead and research ruling 2026-12-23 (variant B: the aim stays, the result stands beside it)

- [X] T015 [US3] tests/core_standalone/phrase_end_engine_check.cpp: case `lastbar` names each engine's open ends exactly (kOpenAtHalfBar), the same for each seed, all with the reason "no note in the cadence chord"
- [X] T016 [US3] kOpenAtHalfBar confirmed by the test's own run (mg_core_tests of c8dd57bfd3, 2026-12-23) and the list entered in SC-005 of spec.md
- [X] T017 [US3] Case `lastbar` also reads a 2/4 plan, where `phrase_elision` needs the lengthening (3 ends counted in compiled notes with an earlier build): run it (core.mg4153_phrase_end_engine.lastbar Passed, group-logs/g5/t2.log)

## Gate 4c review (2026-12-25)

- Checklists judged by an outside reader in this review: all met except requirements.md 'Feature meets measurable outcomes', open because SC-005 records that AC-1 is not met (six engines leave half-bar ends open) and SC-001 waits on MG-4442.
