---
description: "Task list for MG-5351: the merge window names the new numbers"
---

# Tasks: The merge window names the new numbers

**Input**: `specs/5351-mg-5351-merge-window-names-new-numbers/`. **Tests**: required and first.
**Rule**: a task is ticked only from a build or test log, which its line then names.

## Phase 1: User Story 1 - The person reads which numbers are new (P1, MVP)

**Goal**: old and new number in the window. **Independent test**: test_studio_merge. No setup or foundation is needed.

- [x] T001 [P] [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.workspace_selective_merge_standalone no. 5716 Passed) The text for a track, one note, many notes, none and an answer's copy, in `tests/core_standalone/workspace_selective_merge_check.cpp` (FR-001, FR-002, FR-004)
- [x] T002 [P] [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_studio_merge no. 2123 Passed) The window before and after the merge in `tests/gui/test_studio_merge.cpp` (FR-001 to FR-004)
- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.workspace_selective_merge_standalone no. 5716 Passed) `newNumbersText` in `include/midigenesis/workspace/selective_merge.h` and `src/workspace/selective_merge.cpp` (FR-001, FR-002)
- [x] T004 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_studio_merge no. 2123 Passed) The two sentences in `src/gui/merge_dialog.cpp`, with the text from `src/gui/document.h` and `src/gui/document.cpp` (FR-003, FR-005)

## Phase 2: Polish

- [x] T005 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: professional.md:1081-1082) Replace the sentence about the gap in `docs/guides/professional.md`
- [x] T006 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_studio_merge no. 2123, core.workspace_selective_merge_standalone no. 5716 Passed) Build and run the test selection of `quickstart.md` green

## Dependencies

T001 and T002 first, then T003, then T004 (it calls T003's function); T005 at any time; T006 last.

**In parallel**: T001 and T002 (different files); T005 beside T003.

**Order of delivery**: one story, delivered as a whole.
