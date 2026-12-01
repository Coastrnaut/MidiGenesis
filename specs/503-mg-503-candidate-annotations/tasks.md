# Tasks: MG-503 Candidate annotations

**Input**: spec.md, plan.md, data-model.md, contracts/candidate-annotations.md, research.md, quickstart.md
**Tests**: required (constitution V; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Register `core.candidate_annotations` in `tests/candidate_feedback.cmake` and `test_candidate_annotations_sqlite` (workspace_qt, Qt builds only)
- [X] T002 [P] Register source S891 (W3C Web Annotation Data Model 3.2, 3.3.1, 3.3.5) in `docs/research/*` and `docs/round3/research/research-review.md`; write `docs/round3/research/mg-503-candidate-annotations.md`

## Phase 2: Foundational (tests first)

- [X] T003 Declare the contract in `include/midigenesis/orchestration/candidate_annotations.h` with stubs in `src/orchestration/candidate_annotations.cpp`
- [X] T004 Write `tests/core_standalone/candidate_annotations_check.cpp`, `tests/workspace_qt/test_candidate_annotations_sqlite.cpp` and `tests/gui/test_candidate_annotation_panel.cpp` (stub panel); build and record the red phase in `.autonomy/evidence/MG-503/red-phase.log`

## Phase 3: User Story 1 - Note, favourite and tag (P1)

**Independent test**: saved content equals the cleaned input; nothing else in the song changes.

- [X] T005 [US1] Implement `validatePersonText` and `normalizeAnnotation` ("note (0..2000 bytes; tab/line breaks only; no key-shaped text)", "tags (0..16; each 1..32 of `[a-z0-9 _-]` after trim and lower-casing; unique; sorted)") in `src/orchestration/candidate_annotations.cpp`
- [X] T006 [US1] Implement `saveCandidateAnnotation` (person only, read-only refused, candidate loaded and verified, one transaction: brief blob + `candidate.annotation` event with version; identical content stores nothing) and `clearCandidateAnnotation`

## Phase 4: User Story 2 - Survive restart (P1)

**Independent test**: reopen (memory and SQLite, also read-only) lists identical annotations.

- [X] T007 [US2] Implement readers `candidateAnnotation`, `annotationHistory`, `taskAnnotations` with blob hash verification (orch.annotation.record on damage)

## Phase 5: User Story 3 - Find candidates again (P2)

- [X] T008 [US3] Implement `candidatesWithTag` and `favoriteCandidates` (candidate storage order)

## Phase 6: User Story 4 - Change or clear (P2)

- [X] T009 [US4] Implement the undocked `src/gui/candidate_annotation_panel.{h,cpp}` (candidate, note editor, favourite, tags, Save, Clear with the history notice, tag filter and favourites-only list, status; accessible names)

## Phase 7: Polish

- [X] T010 Capability-map rows in `docs/round3/ux/capability-map.md`; `python -I scripts/ux_capability_check.py`; `python -I scripts/research_check.py`
- [X] T011 Native verification (Release build; targeted ctest incl. candidate store and role context regressions; core Release build and `core.candidate_annotations`); logs and README in `.autonomy/evidence/MG-503/`; scoped commit

## Dependencies

Setup and foundational first; US1 -> US2 -> US3 (same source file); panel (T009) after the core; polish last.

## Parallel opportunities

T002 parallel with T003/T004. Optional real validation: none (owner walkthrough not claimed).

## Implementation strategy

MVP = US1 + US2 (durable, non-mutating annotations); then filters and the panel.

## Phase 8: Convergence

- [X] T012 Name the real-file restart test as registered (`test_candidate_feedback_sqlite`, shared with MG-504) in `.autonomy/evidence/MG-503/README.md` and run it in the targeted ctest, per plan: Testing (partial)
