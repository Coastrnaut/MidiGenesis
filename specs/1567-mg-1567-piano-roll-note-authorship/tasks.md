# Tasks: Who wrote each note in the piano roll (MG-1567)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/authorship.md](contracts/authorship.md)

**Tests**: requested by the ledger acceptance (`backlog.cap_0200.ac01_note_authorship_shown`).

## Phase 1: Setup

- [X] T001 Confirm the read calls needed exist on the Song Workspace Service (history, revisionMetadata, snapshotAt) in include/midigenesis/workspace/service.h; no change there

## Phase 2: Foundational (Qt-free)

- [X] T002 Add include/midigenesis/pianoroll/authorship.h: NoteAuthor, AuthoredVersion, NoteAuthorship, TrackAuthorship, authorMark, authorWords, trackAuthorshipText, noteAuthorship, AuthorshipTracker
- [X] T003 Implement the fold in src/pianoroll/authorship.cpp: "Changed note = present before and after with any difference in (track, start, duration, pitch, velocity, articulation, motif); lock flags are ignored"; restored notes take the author they had in the restored entry
- [X] T004 Implement AuthorshipTracker in src/pianoroll/authorship.cpp: newest <= 1000 versions of the branch, Agent or provider = model, User = person, System = unknown, incremental when the cached head is in the new history

## Phase 3: User Story 1 - see which notes the model wrote (P1)

- [X] T005 [US1] Write tests/core_standalone/pianoroll_authorship_check.cpp: fold rules (3 of 16 notes by a model, then 1 back to a person, restore, lock-only change, system version unknown, truncated) and a real in-memory workspace with person and agent commits read by the tracker
- [X] T006 [US1] Register `backlog.cap_0200.ac01_note_authorship_shown` in tests/pianoroll.cmake
- [X] T007 [US1] Add `setNoteAuthorship` and `authorshipText` to src/gui/pianoroll_raster.h/.cpp; prefix note labels with the mark; tooltip and description carry the active track's line
- [X] T008 [US1] In src/gui/pianoroll_edit.h/.cpp keep an AuthorshipTracker; on refresh, when the document is attached, update and push to the view; otherwise push an unknown (no history) authorship

## Phase 4: User Story 2 - read it without colour (P2)

- [X] T009 [US2] Append ", written by a model/person" or ", author unknown" to each note's accessible description in src/gui/pianoroll_accessible.cpp when the history is known

## Phase 5: Polish

- [ ] T010 Build `mg_core_tests` and `mg_studio_tests` (build token) and run `backlog.cap_0200.ac01`, `core.pianoroll_`, and the layered roll studio suites touched (`test_layered_roll`)
- [ ] T011 Re-run the targeted tests after the final `git merge main`

## Dependencies

T002 → T003 → T004 → T005 → T006; T007 → T008 → T009 after T004; T010, T011 last.

## Parallel example

T007..T009 (view) while T005 is written.

## Implementation strategy

MVP = US1 (fold + tracker + marks); US2 adds spoken descriptions.
