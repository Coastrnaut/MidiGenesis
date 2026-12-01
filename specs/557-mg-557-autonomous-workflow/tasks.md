# Tasks: MG-557 Autonomous workflow

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/autonomous-journey.md](contracts/autonomous-journey.md)
**Tests**: required (constitution V, test-first).

## Phase 1: Setup

- [X] T001 Research note docs/round3/research/autonomous-workflow.md (reused sources S681, S680, S310; S681 already registers the levels-of-automation paper)

## Phase 2: Foundational (tests first)

- [X] T002 Register usability.autonomous_record (--require autonomous, acceptance no_main_overwrite=met and no_unapproved_provider_calls=met), add `autonomous` to the smoke list and journeys_autonomous.cpp to the harness sources in tests/usability.cmake; red phase (.autonomy/evidence/MG-557/red-phase.log)

## Phase 3: User Story 1 - finite budget and cancellation (P1)

- [X] T003 [US1] tests/tools/task_harness/journeys_autonomous.cpp: setup (song on main, draft-auto, autonomous session), Run policy (Autonomous, limit 4 typed, Apply), Run controls Start, MOCK agent run (admission before each simulated request, journal intent only when admitted, stop at the first refusal, bass results staged on the draft), Cancel with confirmation, MOCK request after cancellation refused; main oracles after every step

## Phase 4: User Story 2 - final promotion (P1)

- [X] T004 [US2] Gap step session_promote_control (owner MG-369); Edit > Merge from branch (source draft-auto, Prepare, Merge); oracles: +1 main version, parent = previous head, content = draft; request counts; acceptance records; register the journey in harness.h and main.cpp

## Phase 5: Polish

- [X] T005 Timed Release record (3 runs, benchmark check first): .autonomy/evidence/MG-557/autonomous.json + log
- [X] T006 docs/round3/evaluation/task-success.md MG-557 section and summary of all journeys
- [X] T007 Full Release build -j 6 after the main merge, ctest usability.* and governance/docs/policy -j 6; .autonomy/evidence/MG-557/verification.log

## Dependencies

T002 before T003; T003 before T004; T004 before T005.
