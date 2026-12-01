# Tasks: MG-497 Candidate browser

**Input**: Design documents from `specs/497-mg-497-candidate-browser/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/candidate-browser.md

Tests are required (constitution V: test-first). Real-validation: none applicable (no provider, device or human step);
an owner walkthrough of the undocked panel is optional and separate from these automated checks.

## Phase 1: Setup

- [X] T001 Create tests/candidate_comparison.cmake and include it from tests/CMakeLists.txt (Qt-free checks in every preset)
- [X] T002 [P] Register source S880 in docs/research/sources.json, docs/research/source-register.md, docs/round3/research/research-review.md and write docs/round3/research/mg-497-candidate-browser.md

## Phase 2: Foundational

- [X] T003 Declare the contract in include/midigenesis/orchestration/candidate_browser.h (CandidateStatus `undecided | approved | rejected | revise | stale`, CandidateRow, CandidateFilter, CandidateFacets, CandidateBrowser, browseCandidates, filterCandidates) with stub definitions in src/orchestration/candidate_browser.cpp so the red test compiles

## Phase 3: User Story 1 - See every stored candidate (P1)

**Independent test**: every stored candidate appears once with fields equal to its record.

- [X] T004 [US1] Write tests/core_standalone/candidate_browser_check.cpp: guided session on main and collaborative session on a draft branch (session_mode_fixture.h), candidates for intro (2), verse (1) and the collaborative intro (1), one free-standing candidate; field oracle vs stored records (FR-001, FR-002, SC-001); approve / reject / revise decisions and a stale candidate after main moves (FR-003); record red log in .autonomy/evidence/MG-497/red-phase.log
- [X] T005 [US1] Implement browseCandidates in src/orchestration/candidate_browser.cpp: one read transaction over candidate.stored events (oldest first) and record blobs; join session tasks, newest patch decision, branch head token; section label per Clarifications; FR-006 order
- [X] T006 [US1] Implement CandidateRow::text and CandidateBrowser::text (status in words, mock as "scripted test result (mock)", empty text "No candidates are stored for this song.") (FR-009)

## Phase 4: User Story 2 - Narrow the list (P1)

**Independent test**: filtered rows equal an independent filter for every facet value.

- [X] T007 [US2] Extend candidate_browser_check.cpp with the independent filter oracle over every facet value, two combinations and a no-match value (FR-004, FR-005, SC-002)
- [X] T008 [US2] Implement CandidateFilter::matches, filterCandidates and CandidateBrowser::facets (distinct, sorted) in src/orchestration/candidate_browser.cpp

## Phase 5: User Story 3 - Reopen returns the same candidates (P1)

- [X] T009 [US3] Extend candidate_browser_check.cpp: reopen WorkspaceService and SessionService over the same store, compare lists with operator== (FR-008, SC-003); zero events/attempts written by browse and filter (FR-007, SC-004); damaged record -> cand.record error; 500-candidate timing line (NFR-002)

## Phase 6: User Story 4 - Keyboard and screen reader (P2)

- [X] T010 [US4] Write tests/gui/test_candidate_browser_panel.cpp (naming defects none, filters drive rows, Enter on a row emits candidateChosen, empty text) (FR-010)
- [X] T011 [US4] Implement src/gui/candidate_browser_panel.{h,cpp} with object names from the contract
- [X] T012 [US4] Add the panel controls to docs/round3/ux/capability-map.md and run python -I scripts/ux_capability_check.py

## Phase 7: Polish

- [X] T013 Build Release and the Qt-free core in Release presets, run targeted ctest, save logs in .autonomy/evidence/MG-497/ with a README
- [X] T014 Run python -I scripts/research_check.py and ctest -R "^(governance|docs)\." ; commit the feature

## Dependencies

T001-T003 before US1; US2 and US3 extend the US1 check and code; US4 depends on US1-US2. Parallel: T002 with T003; T010
can be drafted while T008 is implemented.

## Implementation strategy

MVP = US1 + US2 + US3 (the acceptance); US4 adds the panel.

## Phase 8: Convergence

- [X] T015 Show the creation time (UTC) in CandidateRow::text and as a panel column, with a check in candidate_browser_check.cpp per FR-002 (partial)
