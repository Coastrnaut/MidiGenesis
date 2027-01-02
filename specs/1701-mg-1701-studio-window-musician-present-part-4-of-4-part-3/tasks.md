# Tasks: The first launch shows the start screen

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [quickstart.md](quickstart.md)

Nothing is left to build: no setup and no foundation tasks. The code came with MG-586. The boxes stay open until an
independent reader confirms them in a written report.

## Phase 1: User Story 1 - The first thing a musician sees (P1)

**Goal**: the start screen, with the focus on Compose with AI and the state "Not connected".

**Independent test**: the two tests of [quickstart.md](quickstart.md).

- [ ] T001 [US1] Code: without a song and without an earlier "don't show again" the start screen opens (FR-001), `shouldShowStartScreen` in `src/shell/start_screen.cpp`
- [ ] T002 [US1] Code: the focus goes to Compose with AI (FR-002), `src/gui/start_screen.cpp`; the state before any choice reads "Not connected" (FR-003), `connectionStateText` in `src/shell/start_screen.cpp`
- [ ] T003 [US1] Test: `shownOnLaunchWithAiFocused` checks screen, focus, state and that no contact is allowed (FR-001 to FR-003, SC-002), in `tests/gui/test_start_screen.cpp`; `test_start_screen` Passed in gate 42
- [ ] T004 [US1] Test: `plainStartShowsTheStartScreen` sees the start screen after the program's own start routine, and none with a song (FR-001, SC-001), in `tests/gui/test_studio_own_profile.cpp`; `test_studio_own_profile` Passed in gate 42

## Dependencies

None; the four can be read in any order. Log: `.autonomy/evidence/MG-1807/20270101T234137Z/test-product.log`.
