---
description: "Task list for MG-5345: the check for colour-only states judges the words that the window shows"
---

# Tasks: The check for colour-only states judges the words that the window shows

**Input**: `specs/5345-mg-5345-cue-audit-shown-words/`. **Tests**: required and first.
**Rule**: a task is ticked only from a build or test log, which its line then names.

## Phase 1: User Story 1 - A state that only colour tells apart is found before it reaches a person (P1, MVP)

**Goal**: the check judges the shown words. **Independent test**: core.noncolor_cues, core.agent_overlay and the tests of both panels. No setup or
foundation is needed.

- [x] T001 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.noncolor_cues no. 5637 Passed) All proposal statuses, the approvals surface and a planted equal pair in `tests/core_standalone/noncolor_cues_check.cpp` (FR-002, FR-003, FR-004)
- [x] T002 [P] [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.agent_overlay no. 5803 Passed) The check's words in the overlay's listing in `tests/core_standalone/agent_overlay_check.cpp` (FR-001)
- [x] T003 [P] [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_agent_overlay_panel no. 1751, test_approval_inbox_panel no. 1769 Passed) The check's words in the panels in `tests/gui/test_agent_overlay_panel.cpp` and `tests/gui/test_approval_inbox_panel.cpp` (FR-001)
- [x] T004 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.noncolor_cues no. 5637, core.agent_overlay no. 5803 Passed) The words in `include/midigenesis/timeline/status_words.h` and the list in `src/timeline/cues.cpp` (FR-001, FR-002, FR-003)
- [x] T005 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.agent_overlay no. 5803, test_agent_overlay_panel no. 1751, test_approval_inbox_panel no. 1769 Passed) The views read them: `src/arrange/agent_overlay.cpp`, `src/arrange/accessible_arrangement.cpp`, `src/gui/agent_overlay_panel.cpp`, `src/gui/approval_inbox_panel.cpp` (FR-001, FR-005)

## Phase 2: Polish

- [x] T006 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: cues.h:7) Name the new surface in the comments of `include/midigenesis/timeline/cues.h`
- [x] T007 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.noncolor_cues no. 5637, core.agent_overlay no. 5803, test_agent_overlay_panel no. 1751, test_approval_inbox_panel no. 1769 Passed) Build and run the test selection of `quickstart.md` green

## Dependencies

T001 to T003 first (red), then T004, T005 and T006; T007 last.
