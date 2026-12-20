# Tasks: Exclusive solo in the track mixer

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/exclusive-solo.md](contracts/exclusive-solo.md)
**Tests**: requested by the spec (SC-003 names the acceptance test).

## Phase 1: Setup

- [ ] T001 Confirm the slot build tree has `mg_studio_tests` and `mg_core` targets (build/windows-msvc-ninja/Release); no new files or CMake targets are needed

## Phase 2: Foundational

- [ ] T002 Declare and implement `Status setExclusiveSolo(Composition& c, StableId track)` in include/midigenesis/export/mixer.h and src/export/mixer.cpp: `mixer.no_track` "the track no longer exists" when missing; `mixer.no_change` "the track is already the only soloed track" when `track` is the only soloed track; otherwise `solo == (id == track)` for every track and nothing else changes

## Phase 3: User Story 1 - Hear only this track, then go back (P1)

**Goal**: one action solos one track alone; one Undo restores the earlier solo set.
**Independent test**: `backlog.cap_0237.ac02_exclusive_solo_one_undo`.

- [ ] T003 [US1] Write the offscreen slot `exclusiveSoloOneUndo` in tests/gui/test_track_mixer.cpp: tracks A, B, C with notes, A and B soloed; exclusive solo on C through the `mixerExclusiveSolo` button with C as the current row; assert only C soloed, State texts ("Audible" for C, "Silent: another track is soloed" for A and B), mute unchanged; one undo restores A and B soloed and C not; a second call on an already-only-soloed track adds no undo step and shows the no-change text; a missing id is refused
- [ ] T004 [US1] Add `bool setExclusiveSolo(StableId track, QString* error = nullptr)` to src/gui/track_mixer.h/.cpp, applying `exporter::setExclusiveSolo` through `applyScore` with the label "Solo only this track"
- [ ] T005 [US1] Add the button `mixerExclusiveSolo` ("Solo only this track", accessible name and description) acting on the table's current row and enabled only when there is one, plus a row context-menu action `mixerExclusiveSoloAction` with the same text, in src/gui/track_mixer.cpp
- [ ] T006 [US1] Register `backlog.cap_0237.ac02_exclusive_solo_one_undo` = `mg_studio_tests test_track_mixer exclusiveSoloOneUndo` with RESOURCE_LOCK qt-offscreen, TIMEOUT 300 and the offscreen ENVIRONMENT in tests/qt/CMakeLists.txt

## Phase 4: Polish

- [ ] T007 Build `mg_studio_tests` through the build token and run `backlog.cap_0237.ac02|test_track_mixer` (offscreen) through the test token; both pass

## Dependencies

T001 -> T002 -> T004 -> T005; T003 and T006 after T005 (same files otherwise); T007 last. No parallel tasks (each task
touches the previous task's files).

## Implementation strategy

MVP = User Story 1 (the whole feature).
