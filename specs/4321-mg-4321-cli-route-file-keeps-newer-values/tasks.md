# Tasks: Two running programs do not undo each other in the Claude Code settings (MG-4321)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/settings-file.md, quickstart.md in this folder

**Prerequisites**: plan.md, spec.md

**Predecessor**: MG-4365 (branch `spec/next-consent`), whose code stores and asks the withdrawals. Do not start before it is merged; read its version of `src/qt/cli_studio_route.cpp` first.

**Tests**: requested; written first and red for the right reason on today's code. `holdBeforeSendAsksNoProgram`, `nothingNewIsStarted` and `oneWindowWritesTheSameFile` are green on today's code and red with their planted fault.

**Organization**: by user story. A box is ticked only from a build and a log.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 tests/qt/test_claude_cli_studio_route.cpp: the rig can open a second route on the same settings file; the stand-in counts its starts and can answer `--version` slowly

## Phase 2: Foundational - one way to change the file

**Goal**: hold, read, change one thing, store, let go.

- [ ] T002 tests/qt/test_claude_cli_studio_route.cpp: `oneWindowWritesTheSameFile`, `damagedFileStartsNothing`, `heldFileStartsNothing` (the lock is held by a second process or a lock object of the test) (FR-008, FR-012)
- [ ] T003 include/midigenesis/qt/cli_studio_route.h, src/qt/cli_studio_route.cpp: the changing way with `cli-route.lock` (at most 5 seconds, a refusal when it is not obtained); reading replaces the state and the log only after the values were checked; unknown fields stay; the state is guarded and `state()` gives a copy; its callers in src/gui/cli_route_settings_panel.cpp and src/gui/factory_ask_view.cpp are adapted
- [ ] T004 src/qt/cli_studio_route.cpp: `choose`, `setSettings` (with the set of touched fields), `setProgram`, `recordConsent` (version and model of the question), and what MG-4365 marks in this file, go this way; a turning off that was not stored is laid over every later look

## Phase 3: User Story 1 - What I forbid in one window holds in the other (P1)

**Goal**: the file decides at the preview, at Send and before the start.

**Independent Test**: two routes, starts of the stand-in.

- [ ] T005 [US1] tests/gui/test_cli_send_preview.cpp: `lowerLimitHoldsInTheOtherWindow`, `turnedOffHoldsInTheOtherWindow`, `otherModelNeedsANewPreview` (FR-003, FR-006)
- [ ] T006 [US1] tests/qt/test_claude_cli_studio_route.cpp: `runningSendBringsNoLimitBack`, `unsavedTurningOffHoldsHere` (FR-001, FR-008)
- [ ] T007 [US1] src/qt/cli_studio_route.cpp: `prepare`, `check`, `send` and `beforeStart` read anew; `cli.settings.changed`; src/gui/cli_send_preview.cpp: the pause limit in the text goes by what was read

## Phase 4: User Story 2 - A change in one window leaves the rest alone (P1)

**Goal**: the page stores touched fields only and shows the file.

**Independent Test**: two settings pages on one file.

- [ ] T008 [US2] tests/gui/test_cli_send_preview.cpp, beside `settingsSectionOptInAndAnnounced`: `otherLimitStaysWhenIStoreTheModel`, `replacedValueIsNamed`, `openedPageShowsTheFile`, `typedFieldIsKept` (FR-001, FR-002, FR-009)
- [ ] T009 [US2] tests/qt/test_claude_cli_studio_route.cpp: `consentsOfTwoSongsStay` (FR-007)
- [ ] T010 [US2] src/gui/cli_route_settings_panel.cpp and its header: marks of touched fields, the file is read when the page is shown, the sentence about a replaced value

## Phase 5: User Story 3 - The calls of both windows are counted (P1)

**Goal**: the cap holds for all windows together.

**Independent Test**: two routes at the same moment.

- [ ] T011 [US3] tests/qt/test_claude_cli_studio_route.cpp: `lastCallStartsOnce` (two threads, one route each, after the pattern of `twoWritersLoseNoAnswer`), `callsOfBothAreCounted`, `logKeepsBothWindows` (FR-004, FR-005)
- [ ] T012 [US3] src/qt/cli_studio_route.cpp, `beforeStart`: the last check, the row of a proof run and the count under one lock; the larger count plus 1

## Phase 6: User Story 4 - A hold is seen up to the last moment (P1)

**Goal**: the hold is asked directly before the start.

**Independent Test**: a slow `--version`.

- [ ] T013 [US4] tests/qt/test_claude_cli_studio_route.cpp: `holdDuringTheProgramCheckStopsTheSend`, `holdBeforeSendAsksNoProgram`, `nothingNewIsStarted` (FR-010, FR-011)
- [ ] T014 [US4] src/qt/cli_studio_route.cpp, `beforeStart`: the hold after the network mode and before the lock; the refusal is logged as the one at Send

## Phase 7: Polish

- [ ] T015 [P] docs/guides/ai-composer.md: the sentence of contracts/settings-file.md
- [ ] T016 Planted faults of the table in spec.md, one build each, each turns exactly its test red; written down in the commit message of the tests
- [ ] T017 Run quickstart.md, steps 1 to 4

## Dependencies

Phase 2 comes first. Stories 1 to 4 build on it; stories 1, 3 and 4 change the same function and are done one after the other. Story 2 is independent of them. The first useful part is phase 2 with story 1.
