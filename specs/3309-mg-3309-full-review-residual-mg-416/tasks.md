# Tasks: MG-3309 Full-review residuals near MG-416

**Input**: spec.md, plan.md, research.md, contracts/tests.md

## Phase 1: Setup

- [X] T001 Create tests/gui/test_held_space_stop.cpp with the MG-416 keyboard rig (PianoKeyboardWidget beside a LayeredRollWidget, RecordingAudition) and MG_QTEST_MAIN

## Phase 2: User Story 1 - A held Space never leaves a stuck note (P1)

- [X] T002 [US1] Slot heldSpaceStops, keyboard part: Space press, FocusOut -> events exactly on, off; Space release adds nothing; FocusIn, Space press/release -> exactly one more on, off (tests/gui/test_held_space_stop.cpp)
- [X] T003 [US1] Slot heldSpaceStops, destroy part: a second keyboard on the same roll with its own recorder, Space held, deleted -> on, off (tests/gui/test_held_space_stop.cpp)
- [X] T004 [US1] Slot heldSpaceStops, strip part: studio strip and auditioner, Space held, FocusOut -> inactive with stop reason "focus_lost"; release changes nothing; next Space press active, release inactive (tests/gui/test_held_space_stop.cpp)
- [X] T005 [US1] Slot heldSpaceStopsPlanted: test-only keyboard subclass whose focus-out only forwards to QWidget (MG-416's stop reverted) keeps sounding; the oracle names the stuck note (tests/gui/test_held_space_stop.cpp)

## Phase 3: Polish

- [X] T006 Register test_held_space_stop and backlog.mg_3309.{ac01,ac01_planted} in tests/qt/CMakeLists.txt (offscreen, TIMEOUT 600, RESOURCE_LOCK qt-offscreen)
- [X] T007 Build mg_studio_tests and run ctest "^(backlog\.mg_3309\.|test_held_space_stop|test_layered_roll_keyboard|test_key_audition)"; fix product code only if a scenario fails

## Dependencies

T001 first; T002-T005 in one file, sequential; T006-T007 last. MVP: T002.
