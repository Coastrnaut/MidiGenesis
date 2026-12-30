---
description: "Task list for MG-5345: the check for colour-only states judges the words that the window shows"
---

# Tasks: The check for colour-only states judges the words that the window shows

**Input**: `specs/5345-mg-5345-cue-audit-shown-words/`. **Tests**: required and first.
**Rule**: a task is ticked only from a build or test log, which its line then names.

## Phase 1: User Story 1 - A state that only colour tells apart is found before it reaches a person (P1, MVP)

**Goal**: the check judges the shown words. **Independent test**: core.noncolor_cues, core.agent_overlay and the tests of both panels. No setup or
foundation is needed.

- [ ] T001 [US1] All proposal statuses, the approvals surface and a planted equal pair in `tests/core_standalone/noncolor_cues_check.cpp` (FR-002, FR-003, FR-004)
- [ ] T002 [P] [US1] The check's words in the overlay's listing in `tests/core_standalone/agent_overlay_check.cpp` (FR-001)
- [ ] T003 [P] [US1] The check's words in the panels in `tests/gui/test_agent_overlay_panel.cpp` and `tests/gui/test_approval_inbox_panel.cpp` (FR-001)
- [ ] T004 [US1] The words in `include/midigenesis/timeline/status_words.h` and the list in `src/timeline/cues.cpp` (FR-001, FR-002, FR-003)
- [ ] T005 [US1] The views read them: `src/arrange/agent_overlay.cpp`, `src/arrange/accessible_arrangement.cpp`, `src/gui/agent_overlay_panel.cpp`, `src/gui/approval_inbox_panel.cpp` (FR-001, FR-005)

## Phase 2: Polish

- [ ] T006 Name the new surface in the comments of `include/midigenesis/timeline/cues.h`
- [ ] T007 Build and run the test selection of `quickstart.md` green

## Dependencies

T001 to T003 first (red), then T004, T005 and T006; T007 last.
