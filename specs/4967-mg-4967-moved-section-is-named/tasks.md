# Tasks: A part made for one section is not placed under another without a word (MG-4967)

**Input**: Design documents from `specs/4967-mg-4967-moved-section-is-named/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/moved-section.md

**Tests**: asked for by the spec (SC-001 to SC-003).

## Phase 1: Setup

- [x] T001 Read the routes of research.md in the code again and correct the table in specs/4967-mg-4967-moved-section-is-named/research.md (FR-008)

## Phase 2: Foundational

- [x] T002 Write the rule and its words in include/midigenesis/workspace/moved_section.h and src/workspace/moved_section.cpp (FR-001, FR-002, FR-003)
- [x] T003 [P] Write the core check in tests/workspace/stale_edit/moved_section_check.cpp and register it in tests/workspace/CMakeLists.txt: swapped,
  moved, put in front, renamed, second section of a name renamed, change after the last bar, no sections (FR-001 to FR-003, SC-002)

## Phase 3: User Story 1 - A proposal for a moved section is refused (P1)

**Goal**: no acceptance under another section. **Independent test**: `core.mg4967.*`, `cli.mg4967.accept`

- [x] T004 [US1] Add the finding to the shared comparison in src/workspace/stale_proposal.cpp and its words in src/workspace/stale_edit.cpp (FR-004)
- [x] T005 [US1] Test `studio proposals list` and `studio proposals accept` with the merge option in tests/cli/studio/reports/stale_parts_check.cpp:
  refused, words, nothing stored; a rename is accepted (FR-004, FR-007, SC-001, SC-002)

## Phase 4: User Story 2 - The approval inbox makes no replacement in the wrong place (P1)

**Goal**: no replacement for a moved section. **Independent test**: `test_approval_inbox_panel`

- [x] T006 [US2] Add the reason `section` in src/orchestration/conflict_resolution.cpp (FR-005)
- [x] T007 [US2] Test the real panel in tests/gui/test_approval_inbox_panel.cpp: no replacement, the reason, the candidate still waits; after a rename
  the replacement is made (FR-005, SC-001, SC-002)

## Phase 5: User Story 3 - A promotion says it (P2)

**Goal**: promotions name the move. **Independent test**: `cli.mg4737.*`, `test_mg4737_promotion_window`

- [x] T008 [US3] Name moved sections in src/workspace/changed_since_draft.cpp and src/gui/promotion_notice.cpp, with the field in the output
  descriptions of src/mcp/tools/song_workspace_tools.cpp and src/cli/studio/studio_branch.cpp (FR-006)
- [x] T009 [US3] Add the case to every promotion route: tests/core_standalone/changed_song_fixture.h, tests/cli/studio/reports/changed_since_draft_check.cpp,
  tests/workspace_qt/test_mg4737_ws_promote.cpp and the window in tests/gui/test_mg4737_promotion_window.cpp (FR-006, FR-007, SC-001)

## Phase 6: Polish

- [x] T010 Run the tests with each planted fault (patches outside the repository) and without it (SC-003) (Decision 494, 2026-12-31: not a risk area; no planted run is claimed here, the ordinary test moved_section_check is enough.)
- [x] T011 Run the neighbouring suites: stale, conflict, inbox, merge, promote, Develop panel (FR-007)
- [x] T012 Renew the generated lists in a separate last commit

## Dependencies

T002 before T004, T006 and T008. The stories do not depend on each other. T010 to T012 come last.

## Parallel example

T003 can be written beside T004; T005, T007 and T009 are in different files.

## Implementation strategy

Story 1 first: it closes the reported fault. Stories 2 and 3 use the same rule.
