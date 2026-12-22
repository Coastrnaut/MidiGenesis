# Tasks: Promotion preview with timing and conflicting edits (MG-3025)

**Input**: specs/3025-mg-3025-cap-workspace-locks-promotion-preview-eng/ (spec, plan, research, data-model, contracts/promotion-preview.md, quickstart)

**Tests**: required (SC-001..SC-003). Feature test regex: `^backlog\.mg_3025\.` (also rerun `^backlog\.r8_208\.`, the existing preview test, unchanged)

**Splits**: MG-3025-gui (promotion dialog shows the lists); no task here touches src/gui.

## Phase 1: Setup

- [ ] T001 Read include/midigenesis/workspace/promotion_view.h, src/workspace/promotion_view.cpp (where the base, candidate and target head envelopes are loaded), include/midigenesis/workspace/version_diff.h, include/midigenesis/core/time.h (`TimeMap::positionAt`, `formatPosition`), tests/core_standalone/promotion_view_check.cpp and tests/candidate_decisions.cmake lines 97-100

## Phase 2: Foundational

- [ ] T002 In include/midigenesis/workspace/promotion_view.h add `NoteSpan`, `NoteTiming`, `ConflictingEdit` and the members `timing` ("timing[i].note == notes[i].note"), `conflicts` ("ascending note id; empty without a target"), `targetCompared` and `detailText()` per contracts/promotion-preview.md (include "midigenesis/core/time.h" for `MusicalPosition`); in the oracle T008 also assert `timing.size() == notes.size()`; leave every existing member, `previewPromotion`'s signature and `text()` unchanged

## Phase 3: User Story 1 - changed notes with timing (P1)

**Independent test**: `backlog.mg_3025.ac01_changed_notes_with_timing`.

- [ ] T003 [US1] In src/workspace/promotion_view.cpp, after `notes` is filled, fill `timing`: for each NoteChange, `before` = {base score `timeMap.positionAt(before->start)`, `before->duration`} when `before` is set, `after` = {candidate score `timeMap.positionAt(after->start)`, `after->duration`} when `after` is set (stale previews included, from the stored versions)
- [ ] T004 [US1] Mode `timing` in tests/core_standalone/promotion_view_check.cpp: a planted candidate that moves one note from 3.1.0 to 3.3.0, lengthens another from 240 to 480 and adds a third, and a candidate with a 3/4 meter from bar 5 placing a note after the change; the lists and positions match; print `promotion_view_check: OK timing`

## Phase 4: User Story 2 - conflicting edits (P1)

**Independent test**: `backlog.mg_3025.ac01_conflicting_edits`.

- [ ] T005 [US2] In src/workspace/promotion_view.cpp, when a target branch is given and its head read, set `targetCompared = true` and compute `diffEnvelopes(baseEnvelope, targetHeadEnvelope).notes`; `conflicts` = the note ids present there and in `notes`, each with both sides' kind and fields, ascending; no target -> empty and false; target head == base -> empty and true
- [ ] T006 [US2] Implement `detailText()`: one line per changed note "note N: <before or '-'> len L -> <after or '-'> len L" with `formatPosition`, then "conflict note N: target <fields>; candidate <fields>" lines, or "no conflicting edits" (target compared) / "no target compared"
- [ ] T007 [US2] Mode `conflicts`: a planted target that changed note 7's pitch and note 9's velocity since the base, a candidate that changes notes 7 and 12; exactly one conflict (note 7, target [pitch]); a target that removed a note the candidate changes gives a conflict of kind removed; no target gives "no target compared"; print `promotion_view_check: OK conflicts`

## Phase 5: Planted rejection

- [ ] T008 Mode `planted`: an oracle `previewHolds(preview, base, candidate, targetHead)` recomputing timing and conflicts from the stored envelopes; it rejects four planted previews (a changed note left out, a wrong position, note 7's conflict missing, note 9 listed as a conflict) and accepts the real ones; print `promotion_view_check: OK planted`
- [ ] T009 Register in tests/candidate_decisions.cmake beside `backlog.r8_208.ac01`: `backlog.mg_3025.ac01_changed_notes_with_timing` (timing), `backlog.mg_3025.ac01_conflicting_edits` (conflicts), `backlog.mg_3025.ac01_planted_preview_rejected` (planted), each `COMMAND mg_core_tests promotion_view_check <mode>` with PASS_REGULAR_EXPRESSION `promotion_view_check: OK <mode>`

## Phase 6: Polish

- [ ] T010 Add core-step-dropped rows if the core filter drops the tests; run the interface-index check (MODE=check, "0 defects")
- [ ] T011 Build `mg_core_tests` through the build token; run `ctest -R "^backlog\.mg_3025\.|^backlog\.r8_208\."`

## Dependencies

T001 -> T002 -> T003 -> T004; T002 -> T005 -> T006 -> T007; T004, T007 -> T008 -> T009 -> T010 -> T011.

## Parallel opportunities

None inside one file pair; the test modes T004, T007 and T008 share one file and run in order.

## Implementation strategy

MVP: US1 (timing), then US2 (conflicts), then the planted oracle.
