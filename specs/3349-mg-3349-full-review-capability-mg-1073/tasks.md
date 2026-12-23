# Tasks: MG-3349 A variant's difference shows timing, contour and accompaniment changes apart

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [quickstart.md](quickstart.md)
**State**: spec ahead. Nothing is implemented; every box stays open until the code is written, built and run in a shared round.
**Tests**: requested (FR-004); written first and expected to fail before T004-T006.

## Phase 1: Setup

- [ ] T001 Register `backlog.mg3349.ac01_difference_split` (`mg_studio_tests test_variant_generation_panel differenceSplit`, the slot of T003 only) in tests/qt/CMakeLists.txt next to backlog.cap_0173.ac01_export_dialog_keyboard_only (lines 609-611: TIMEOUT 300, the same PATH, QT_QPA_PLATFORM=offscreen and QT_PLUGIN_PATH environment); the program itself is already globbed from tests/gui (line 565)

## Phase 2: Foundational

- [ ] T002 Add the fields of data-model.md to `VariantDifference` in include/midigenesis/orchestration/variant_jobs.h:157-160: `std::size_t melodyTiming = 0, melodyContour = 0, melodyBoth = 0, accompaniment = 0; bool hasMelody = false;` (existing fields and their order unchanged), and extend the comment above it with the definitions of spec §Clarifications

## Phase 3: User Story 1 - See what kind of change a variant made (P1)

**Goal**: each stored variant's Difference cell adds melody timing, melody contour and accompaniment counts after the unchanged existing text.
**Independent test**: the new case of tests/gui/test_variant_generation_panel.cpp with five planted stored variants.

### Tests (first)

- [ ] T003 [US1] Add the slot `differenceSplit()` to tests/gui/test_variant_generation_panel.cpp, reusing the fixture of `duplicatesAndDifference` (line 381): a dev song with one Lead track and a bass and drum track; five stored variants planted as US1 scenarios 1-4 (three melody notes later; two melody pitches changed; four bass notes added and one drum note changed; one melody note with pitch and start changed) and scenario 5 on a copy of the song with the Lead role changed to Other. For each row assert (a) the cell text starts with the existing "+A -R ~M notes, bars F-T" exactly as `difference` gives it, (b) the rest equals the expected split of US1 word for word, (c) the AccessibleDescriptionRole has the spoken split, (d) `jobs->difference(...)` returns the expected `melodyTiming`, `melodyContour`, `melodyBoth`, `accompaniment` and `hasMelody`. Also: a velocity-only melody change counts in neither number; a provider-style patch that repeats an unchanged pitch beside a changed start counts as timing only (plan §Design 1); an empty patch shows the all-zero split. Planted copy (`MG_TEST_PLANT=split-from-total`, read in the test only): the expected split is computed from the changed total with every change counted as timing, and the test asserts the panel text differs from it for scenarios 2 and 3 (SC-002)

### Implementation

- [ ] T004 [US1] In `VariantJobService::difference` (src/orchestration/variants/variant_jobs.cpp:781-814), after the bar range: find each note's track by id in `cand` (added and changed notes) or `baseScore` (removed notes); melody = track role `TrackRole::Lead`; for each `patch.modify` entry compare the candidate and base note values (start or duration differ → timing; pitch differs → contour; both → melodyBoth += 1); an accompaniment note counts once if any value differs; added and removed accompaniment notes count once each; added and removed melody notes count in no split number; `hasMelody` = the candidate has a Lead track. No Qt; nothing stored
- [ ] T005 [US1] In src/gui/variant_generation_panel.cpp:463-479 append to `diffText` `"; melody: timing %1, contour %2; accompaniment %3"` (with " (a note can count in both)" after the contour number when `melodyBoth > 0`), or `"; no melody track; accompaniment %1"` when `!hasMelody`; append to `diffWords` `"; melody: %1 timing changes, %2 contour changes; accompaniment: %3 notes"` or `"; no melody track; accompaniment: %1 notes"`. The existing text before it and the "difference unavailable (%1)" path stay unchanged
- [ ] T006 [US1] Extend the MG-1073 header comment of src/gui/variant_generation_panel.h:10-12 with one sentence on the MG-3349 split

## Phase 4: Polish

- [ ] T007 After the shared build: run `ctest -R "^(backlog\.mg3349\.ac01_difference_split|test_variant_generation_panel)$"`; the existing `duplicatesAndDifference` case must pass unchanged (FR-005, SC-001)
- [ ] T008 Converge: a table of FR-001..FR-005, SC-001, SC-002 and the AC to code line and assertion, written by hand in this folder's notes

## Dependencies

T001 and T002 first; T003 before T004-T006 (it fails until they land); T004 before T005; T007 and T008 after the shared build. Single story, so no parallel story work; T006 may go beside T005 ([P] not marked: both are owned by the same panel change).

## Implementation strategy

One story is the whole feature. If the lead rules a different reading of melody and accompaniment (spec §Assumptions), only T003's expectations and T004's classification change.
