# Tasks: Promotion preview and note lineage (MG-2481)

**Input**: Design documents from `specs/2481-mg-2481-extends-mg-388-candidate-promotion/`
**Tests**: requested by the acceptance (backlog.r8_208.ac01, ac02 with planted faults).

## Phase 1: Setup

- [X] T001 Write RESUME.md in specs/2481-mg-2481-extends-mg-388-candidate-promotion/RESUME.md

## Phase 2: Foundational

- [X] T002 Declare PromotionState, PromotionPreview, NoteOrigin, LineageEntry, PromotionLineage, previewPromotion, promotionLineage in include/midigenesis/workspace/promotion_view.h per contracts/promotion-view.md

## Phase 3: User Story 1 - know what promoting will do (P1)

**Independent test**: backlog.r8_208.ac01 passes; its planted variant fails.

- [X] T003 [US1] `previewPromotion` in src/workspace/promotion_view.cpp: verified candidate and base ("the candidate itself when it has none") via snapshotAt; optional target head; states in the order "not_candidate, stale, already_promoted, name_taken, ready"; delta = diffEnvelopes(base, candidate).notes, deltaCurrent false when stale, otherChanges count; promotedTo from the candidate.promoted payload
- [X] T004 [US1] `PromotionPreview::text()` per the contract in src/workspace/promotion_view.cpp
- [X] T005 [US1] Check modes `preview` and `preview-planted` (hash-only view) in tests/core_standalone/promotion_view_check.cpp: ready with 4 note changes and values, stale, not candidate, name taken, already promoted (after promoteCandidate), target head named, unknown version refused, nothing stored

## Phase 4: User Story 2 - where each note came from (P1)

**Independent test**: backlog.r8_208.ac02 passes; its planted variant fails.

- [X] T006 [US2] `promotionLineage` in src/workspace/promotion_view.cpp: alternative branch forked from a promoted candidate ("ws.promote.lineage" otherwise); per head note origin later (newest first-parent version after the candidate that changed it) / candidate / base; removed notes; alsoCandidate
- [X] T007 [US2] Check modes `lineage` and `lineage-planted` (every note credited to the candidate) in tests/core_standalone/promotion_view_check.cpp: oracle origins after promotion and one later edit, removed note listed, main refused, nothing stored

## Phase 5: Polish

- [X] T008 Register backlog.r8_208.ac01, ac01_planted, ac02, ac02_planted in tests/candidate_decisions.cmake and four rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T009 Build mg_core_tests through the token and run `-R "^(backlog\.r8_208\.|core\.workspace_candidate_promotion_standalone$)"`; record in RESUME.md

## Dependencies

T002 first; US1 then US2 (one source file); T008-T009 last.

## Parallel example

None: one source and one test file.

## Implementation strategy

MVP US1, then US2; one build at the end.

## Phase 6: Convergence

- [X] T010 Exercise the one-line count of non-note changes (a renamed track in the fixture candidate: 1 other change in the count and the text) in tests/core_standalone/promotion_view_check.cpp per FR-004 (partial)
