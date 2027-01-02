# Tasks: A motif answer remembers the bars it was made from (MG-4968)

**Input**: Design documents from `specs/4968-mg-4968-answer-remembers-its-source/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/answer-source.md

**Tests**: asked for by the spec (SC-001 to SC-003).

## Phase 1: Setup

- [x] T001 Register the tests in tests/cli/studio/reports/reports.cmake (SC-001)

## Phase 2: Foundational

- [x] T002 Write the text of the source bars, read it back and compare the bars in src/workspace/answer_source.cpp and src/cli/studio/studio_motif.cpp (FR-001, FR-002,
  FR-006)

## Phase 3: User Story 1 - A stored answer to rewritten bars is refused (P1)

**Goal**: the old answer does not enter the song. **Independent test**: `cli.mg4968.refused`, `cli.mg4968.elsewhere`, `cli.mg4968.older`

- [x] T003 [US1] Refuse on acceptance in src/cli/studio/studio_proposals.cpp and show the state in src/workspace/stale_parts.cpp (FR-003, FR-007)
- [x] T004 [US1] Test refusal both ways, the list, a new answer, a change elsewhere, a change taken back and the stored text in
  tests/cli/studio/reports/answer_source_check.cpp (FR-002, FR-003, FR-006, FR-007, SC-001, SC-002)

## Phase 4: User Story 2 - The window does not prepare such an answer again (P1)

**Goal**: the panel says why and offers a new answer only. **Independent test**: `test_mg4968_answer_source_window`

- [x] T005 [US2] Pass the source bars on in src/gui/develop_idea_panel.cpp and check them in src/workspace/stale_edit.cpp (FR-004)
- [x] T006 [US2] Test both cases with the panel in tests/gui/test_mg4968_answer_source_window.cpp (FR-004, SC-001, SC-002)

## Phase 5: User Story 3 - A promotion says it (P2)

**Goal**: a promotion is not silent. **Independent test**: `cli.mg4968.promoted`

- [x] T007 [US3] Add the sentence in src/workspace/changed_since_draft.cpp and, for the window, src/gui/promotion_notice.cpp (FR-005)
- [x] T008 [US3] Test a promotion with and without the change in tests/cli/studio/reports/answer_source_check.cpp, and
  the window's words in tests/gui/test_mg4968_answer_source_window.cpp (FR-005)

## Phase 6: Polish

- [x] T009 Run the tests with every planted fault (patches outside the repository) and without them (SC-003) (Decision 494, 2026-12-31: not a risk area; no planted run is claimed here, the ordinary tests `cli.mg4968` and `test_mg4968` are enough.)
- [x] T010 Run the neighbouring suites: motif answers, proposals, stale parts, promotions, the Develop idea panel (FR-007)
- [x] T011 Renew the generated lists in a separate last commit

## Dependencies

T002 before T003 to T008. The stories do not depend on each other. T009 to T011 come last.

## Parallel example

T004 and T006 are in different files.

## Implementation strategy

Story 1 first, then the window, then the promotion.
