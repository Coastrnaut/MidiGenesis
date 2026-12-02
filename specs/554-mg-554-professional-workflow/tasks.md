# Tasks: MG-554 Professional workflow

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/professional-journey.md](contracts/professional-journey.md)
**Tests**: required (constitution V, test-first).

## Phase 1: Setup

- [X] T001 Register source S933 (Laubheimer, Flexibility and Efficiency of Use, NN/g 2020) in docs/research/sources.json and docs/research/source-register.md; notes in docs/round3/research/professional-workflow.md

## Phase 2: Foundational (tests first)

- [X] T002 Register usability.professional_record in tests/usability.cmake (--require professional, acceptance shared_revision=met and no_inactive_track_change=met) and add `professional` to the smoke REQUIRE list; red phase: the record test fails before the journey and its record exist (.autonomy/evidence/MG-554/red-phase.log)
- [X] T003 [P] Shared inline helpers in tests/tools/task_harness/journey_helpers.h (findPressableNote, diffSongs with tracks touched, storedSong)

## Phase 3: User Story 1 - layered edits with shortcuts (P1)

- [X] T004 [US1] Journey `professional` setup (workbench fixture plan without its lock) and the two layered edits with per-edit oracles (branch unchanged, parent == previous head, shown == committed token, only the active track changed) in tests/tools/task_harness/journeys_professional.cpp

## Phase 4: User Story 2 - region request, compare, export (P1)

- [X] T005 [US2] Region request through the AI composer Regions tab (bars, request text, Show scope, Save; saved list +1, no version, song unchanged)
- [X] T006 [US2] Comparison through the workbench (Generate; plan-detached refusal = refused_expected with the studio's reason, else select, Compare, Approve with chain oracle); gap MG-511
- [X] T007 [US2] Export production MIDI through the File menu into out/ (>= 1 .mid file; song and versions unchanged); acceptance records; register the journey in harness.h and main.cpp

## Phase 5: Polish

- [X] T008 Timed Release record (3 runs, benchmark check first): .autonomy/evidence/MG-554/professional.json + log
- [X] T009 docs/round3/evaluation/task-success.md MG-554 section
- [X] T010 Release build -j 6 (lead limit), ctest usability.* and governance/docs/policy -j 6, research_check; .autonomy/evidence/MG-554/verification.log

## Dependencies

T002 before T004; T003 before T004-T007; T007 before T008. MVP: US1 + US2.

## Phase 6: Convergence

- [X] T011 Note in contracts/professional-journey.md that the plan-detached case is recognised from the song's plan state (Generate is disabled, so the workbench sets no refusal code) and that the journey returns to the workbench through View > Composer workbench (the AI composer tab row scrolls) per FR-005 (partial)
- [X] T012 Write .autonomy/evidence/MG-554/verification.log with the build, test counts, record command and host load per T010 (partial)
