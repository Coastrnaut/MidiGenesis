# Tasks: The studio starts with a profile of its own

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [quickstart.md](quickstart.md)

Nothing is left to build: no setup and no foundation tasks. The code came with MG-5234. T001 to T005 stay open until an
independent reader confirms them in a written report. T006 is a run that hasn't been done.

## Phase 1: User Story 1 - Separate settings for one start (P1)

**Goal**: a start with a profile keeps everything in that folder and leaves the person's settings and keys alone.

**Independent test**: the three tests of [quickstart.md](quickstart.md).

- [ ] T001 [US1] Code: the switch is read before any setting, folder or key, and a profile that can't be used ends the start with exit code 2 (FR-001, FR-004), `useOwnProfile` in `src/gui/studio_start.cpp`
- [ ] T002 [US1] Code: settings lie in the profile's folder and keys in memory (FR-002, FR-003), `src/qt/studio_profile.cpp` and `src/qt/credentials.cpp`
- [ ] T003 [US1] Test: `leavesThePersonAlone`, its control `seesAStartWithoutTheSwitch`, `settingsWithoutANameAreTheProfiles` and `refusals` (FR-001 to FR-004, SC-001, SC-002), in `tests/gui/test_studio_own_profile.cpp`; `test_studio_own_profile` Passed in gate 42
- [ ] T004 [US1] Test: `studio.startup_own_profile` starts the real program twice with one profile (FR-001, FR-002), in `tests/qt/studio_startup_own_profile.cmake`; `build.studio_own_profile` finds a source file that opens a person's place directly (FR-002), in `tests/cmake/studio_own_profile_test.cmake`; both Passed in gate 42
- [ ] T005 [US1] Reading: every place of a profile is built from its folder, so two folders share no setting (FR-005; no test with two profiles), `src/qt/studio_profile.cpp`
- [ ] T006 [US1] Planted faults, not run yet (SC-003): with `fr002-settings-stay-the-persons.patch`, then with a renewed `fr003-computers-key-store.patch` (both in `C:/GIT/MidiGenesis-tmp/slot4-next/faults-5234/`), `test_studio_own_profile` is red in `leavesThePersonAlone`; green again without them; name the log here

## Dependencies

T001 to T005 can be read in any order. T006 needs a build slot; the patches touch `src/qt/studio_profile.cpp` and
`src/qt/credentials.cpp` and are taken out again. Log: `.autonomy/evidence/MG-1807/20270101T234137Z/test-product.log`.
