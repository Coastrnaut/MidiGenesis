# Tasks: Promotion preview with timing and conflicting edits (MG-3025)

**Input**: specs/3025-mg-3025-cap-workspace-locks-promotion-preview-eng/ (spec, plan, research, data-model, contracts/promotion-preview.md, quickstart)

**Tests**: required (SC-001..SC-003). Feature test regex: `^backlog\.mg_3025\.` (also rerun `^backlog\.r8_208\.`, the existing preview test, unchanged)

**Splits**: none. T012 (window) is outside this group's files.

## Phase 1: Setup

- [ ] T001 Read include/midigenesis/workspace/promotion_view.h, src/workspace/promotion_view.cpp (where the base, candidate and target head envelopes are loaded), include/midigenesis/workspace/version_diff.h, include/midigenesis/core/time.h (`TimeMap::positionAt`, `formatPosition`), tests/core_standalone/promotion_view_check.cpp and tests/candidate_decisions.cmake lines 97-100

## Phase 2: Foundational

- [ ] T002 In include/midigenesis/workspace/promotion_view.h add `NoteSpan`, `NoteTiming`, `ConflictingEdit` and the members `timing` ("timing[i].note == notes[i].note"), `conflicts` ("ascending note id; empty without a target"), `targetCompared` and `detailText()` per contracts/promotion-preview.md (include "midigenesis/core/time.h" for `MusicalPosition`); in the oracle T008 also assert `timing.size() == notes.size()`; leave every existing member, `previewPromotion`'s signature and `text()` unchanged

## Phase 3: User Story 1 - changed notes with timing (P1)

**Independent test**: `backlog.mg_3025.ac01_changed_notes_with_timing`.

- [ ] T003 [US1] In src/workspace/promotion_view.cpp, after `notes` is filled, fill `timing`: for each NoteChange, `before` = {base score `timeMap.positionAt(before->start)`, `before->duration`} when `before` is set, `after` = {candidate score `timeMap.positionAt(after->start)`, `after->duration`} when `after` is set (stale previews included, from the stored versions)
- [ ] T004 [US1] Mode `timing` in tests/core_standalone/promotion_view_check.cpp (before T003): a candidate that moves one note from 2.1.0 to 2.3.0, lengthens another from 240 to 480 and adds a third at 3.1.0, and a candidate with 3/4 from bar 5 that changes only the pitch of the note at tick 9600 (6.1.0, then 6.2.0, "same place"); print `promotion_view_check: OK timing`

## Phase 4: User Story 2 - conflicting edits (P1)

**Independent test**: `backlog.mg_3025.ac01_conflicting_edits`.

- [ ] T005 [US2] In src/workspace/promotion_view.cpp, when a target branch is given: `stagePromotion(service, target, candidate, chosen hash)` without the harmony check; `conflicts` = its conflicts in its order, with both sides' `NoteChange` for a note; ws.merge.nothing -> empty and `targetCompared`; any other error -> `conflictsUnknown` = its code, `targetCompared` false; `changedNoteFields` made public in version_diff.h
- [ ] T006 [US2] Implement `detailText()` per contracts/promotion-preview.md
- [ ] T007 [US2] Mode `conflicts` (before T005): the five pairs of SC-002 with the expected list written down; no target; a target that holds the candidate already (nothing to take); a wrong content hash (not checked, with the code); nothing stored; print `promotion_view_check: OK conflicts`

## Phase 5: Planted rejection

- [ ] T008 Mode `planted`: the checks of T004 and T007 run on a preview with a conflict rule of its own (notes changed on both sides) and the base's meter for both sides must fail for the meter change, the same change, the lock and the same number; print `promotion_view_check: OK planted (own-rule caught)`
- [ ] T009 Register in tests/candidate_decisions.cmake beside `backlog.r8_208.ac01`: `backlog.mg_3025.ac01_changed_notes_with_timing` (timing), `backlog.mg_3025.ac01_conflicting_edits` (conflicts), `backlog.mg_3025.ac01_planted_preview_rejected` (planted), each `COMMAND mg_core_tests promotion_view_check <mode>` with PASS_REGULAR_EXPRESSION `promotion_view_check: OK <mode>`

## Phase 6: Polish

- [ ] T010 Add core-step-dropped rows if the core filter drops the tests; run the interface-index check (MODE=check, "0 defects")
- [ ] T011 Build `mg_core_tests` through the build token; run `ctest -R "^backlog\.mg_3025\.|^backlog\.r8_208\."`; planted fault in the product: the detail text of an unknown conflict list says "no conflicting edits" (red: conflicts)
- [ ] T012 [US2] The Promote candidate window shows `detailText()` before the person chooses; Enter and Esc promote nothing; offscreen user-path test (red when the text is left out)

## Dependencies

T001 -> T004, T007 (tests first) -> T002 -> T003 -> T005 -> T006 -> T008 -> T009 -> T010 -> T011; T012 after T006.

## Parallel opportunities

None inside one file pair; the test modes T004, T007 and T008 share one file and run in order.

## Implementation strategy

MVP: US1 (timing), then US2 (conflicts), then the planted oracle.
