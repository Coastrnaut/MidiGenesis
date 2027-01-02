# Tasks: Promotion preview with timing and conflicting edits (MG-3025)

**Input**: specs/3025-mg-3025-cap-workspace-locks-promotion-preview-eng/ (spec, plan, research, data-model, contracts/promotion-preview.md, quickstart)

**Tests**: required (SC-001..SC-003). Feature test regex: `^backlog\.mg_3025\.` (also rerun `^backlog\.r8_208\.`, the existing preview test, unchanged)

**Splits**: the Promote window (FR-005) is MG-5379. No task here touches src/gui.

## Phase 1: Setup

- [x] T001 (read: reads-night-2.md section 28, bd407b324b) Read include/midigenesis/workspace/promotion_view.h, src/workspace/promotion_view.cpp (where the base, candidate and target head envelopes are loaded), include/midigenesis/workspace/version_diff.h, include/midigenesis/core/time.h (`TimeMap::positionAt`, `formatPosition`), tests/core_standalone/promotion_view_check.cpp and tests/candidate_decisions.cmake lines 97-100

## Phase 2: Foundational

- [x] T002 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3025.ac01_changed_notes_with_timing, 1af310c7ef; read: reads-night-2.md section 28) In include/midigenesis/workspace/promotion_view.h add `NoteSpan`, `NoteTiming`, `ConflictingEdit` and the members `timing` ("timing[i].note == notes[i].note"), `conflicts`, `targetCompared`, `conflictsUnknown` and `detailText()` per contracts/promotion-preview.md (include "midigenesis/core/time.h" for `MusicalPosition`); leave every existing member, `previewPromotion`'s signature and `text()` unchanged

## Phase 3: User Story 1 - changed notes with timing (P1)

**Independent test**: `backlog.mg_3025.ac01_changed_notes_with_timing`.

- [x] T003 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3025.ac01_changed_notes_with_timing, 1af310c7ef; read: reads-night-2.md section 28) [US1] In src/workspace/promotion_view.cpp, after `notes` is filled, fill `timing`: for each NoteChange, `before` = {base score `timeMap.positionAt(before->start)`, `before->duration`} when `before` is set, `after` = {candidate score `timeMap.positionAt(after->start)`, `after->duration`} when `after` is set (stale previews included, from the stored versions)
- [x] T004 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3025.ac01_changed_notes_with_timing, 1af310c7ef; read: reads-night-2.md section 28) [US1] Mode `timing` in tests/core_standalone/promotion_view_check.cpp (before T003): a candidate that moves one note from 2.1.0 to 2.3.0, lengthens another from 240 to 480 and adds a third at 3.1.0, and a candidate with 3/4 from bar 5 that changes only the pitch of the note at tick 9600 (6.1.0, then 6.2.0, "same place"); print `promotion_view_check: OK timing`

## Phase 4: User Story 2 - conflicting edits (P1)

**Independent test**: `backlog.mg_3025.ac01_conflicting_edits`.

- [x] T005 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3025.ac01_conflicting_edits, 1af310c7ef; read: reads-night-2.md section 28) [US2] In src/workspace/promotion_view.cpp, when a target branch is given: `stagePromotion(service, target, candidate, chosen hash)` without the harmony check; `conflicts` = its conflicts in its order, with both sides' `NoteChange` for a note; ws.merge.nothing -> empty and `targetCompared`; any other error -> `conflictsUnknown` = its code, `targetCompared` false; `changedNoteFields` made public in version_diff.h
- [x] T006 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3025.ac01_conflicting_edits, 1af310c7ef; read: reads-night-2.md section 28) [US2] Implement `detailText()` per contracts/promotion-preview.md
- [x] T007 [US2] Mode `conflicts` (before T005): the five pairs of SC-002 with the expected list written down; no target; a target that holds the candidate already (nothing to take); a wrong content hash (not checked, with the code); nothing stored; print `promotion_view_check: OK conflicts`

## Phase 5: Planted rejection

- [x] T008 Faults in the product, as patches (not run without the owner's approval): conflicts from notes changed on both sides (red: conflicts); the base's time map for both sides (red: timing); an unknown conflict list read as "no conflicting edits" (red: conflicts) (Decision 494, 2026-12-31: not a risk area; no further planted run is claimed here, the ordinary tests `backlog.mg_3025.*` are enough.)
- [x] T009 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg_3025.ac01_changed_notes_with_timing, 1af310c7ef; read: reads-night-2.md section 28) Register in tests/candidate_decisions.cmake: `backlog.mg_3025.ac01_changed_notes_with_timing` (timing) and `backlog.mg_3025.ac01_conflicting_edits` (conflicts), each `COMMAND mg_core_tests promotion_view_check <mode>`

## Phase 6: Polish

- [x] T010 Add core-step-dropped rows if the core filter drops the tests; run the interface-index check (MODE=check, "0 defects")
- [x] T011 Build `mg_core_tests` through the build token; run `ctest -R "^backlog\.mg_3025\.|^backlog\.r8_208\."`

## Dependencies

T001 -> T004, T007 (tests first) -> T002 -> T003 -> T005 -> T006 -> T008 -> T009 -> T010 -> T011.

## Parallel opportunities

None inside one file pair; the test modes T004 and T007 share one file and run in order.

## Implementation strategy

MVP: US1 (timing), then US2 (conflicts).
