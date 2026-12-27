# Tasks: MG-1569 Listening notes keep their links

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/listening-notes.md](contracts/listening-notes.md), [quickstart.md](quickstart.md)
**State**: spec ahead; every box stays open until built and run in a shared round. Tests first. Plants live in the tests only.
**Regex**: `^(backlog\.cap_0200\.ac03_listening_note_links|core\.listening_notes|core\.candidate_annotations)$` plus the existing MG-504, MG-505 and MG-511 tests by name at T010.
**Proposed split**: A = T001-T006 (store and links), B = T007-T009 (tab and reopen).

## Phase 1: Setup

- [ ] T001 Register core.listening_notes in tests/candidate_feedback.cmake (pattern of lines 17-20) and backlog.cap_0200.ac03_listening_note_links in tests/qt/CMakeLists.txt as `COMMAND mg_studio_tests test_mg1569_listening_notes` (RESOURCE_LOCK qt-offscreen, TIMEOUT 300, the environment of line 986)

## Phase 2: User Story 1 - My notes lead me back to what I heard (P1)

### Tests (first)

- [ ] T002 [P] [US1] Write tests/core_standalone/listening_notes_check.cpp: save a note on B of pair (A, B) with "text (1-2000 bytes, validatePersonText with lines allowed)" and bars 9-12 ("from <= to"); it stores A, B and B's `candidateRevision`; a request saved with `listeningNote` is listed by the note, and its child is the answer after `applyOfflineRevision`; a refused request shows its state and no answer; a preference with `listeningNote` is listed; two requests from one note are listed oldest first; the request payload (`previewRevisionPayload`) holds no note text; an edit is version 2 with the same links; an agent actor gets orch.listening.not_permitted; a note id of another task gives orch.revision.note and orch.preference.note; a request and a preference saved without a note keep the bytes of the same records made at 5a4c65af3e (fixture hashes); plant: a test-local note view that ignores the stored links fails the link checks
- [ ] T003 [P] [US1] Write tests/gui/test_mg1569_listening_notes.cpp through the compare dock: open pair (A, B), save a note in the Listening notes tab, start a revision from it, run the offline revision, record a preference of the answer over B from the note; close and reopen the song after the head has moved on (a commit on main); reopen the note: the dock shows candidate B with side A, the shown revision id equals the note's and not the head, and the status reads "Revision <id>, not the current head"; plant: reopening at the head (the test computes the head view) fails the revision check; a note whose candidate's revision is missing (planted orphan record) opens nothing and shows the missing-revision status

### Implementation

- [ ] T004 [US1] Add include/midigenesis/orchestration/listening_notes.h and src/orchestration/listening_notes.cpp per the contract (save, edit, read, list; links read from requests and preferences; versions as MG-503 does)
- [ ] T005 [US1] Add optional `listeningNote` to `RevisionRequestSpec`/`RevisionRequestView` (include/midigenesis/orchestration/revision_request.h, src/orchestration/revision_request.cpp; key written only when set, as `revises` at line 353) and to `PreferenceInput`/`PreferenceRecord` (preference_feedback.h, preference_feedback.cpp; as `section` at lines 55 and 96), each checked to name a note of the same task
- [ ] T006 [US1] Include every note version and the links in the MG-511 fingerprint in src/orchestration/comparison_journey.cpp (read-only)
- [ ] T007 [US1] Add src/gui/listening_notes_panel.{h,cpp}: save and edit a note on the open pair, list notes with their requests, answers and preferences, "Ask for a revision" and "Record a preference" from a note (they fill the existing Revision and Preferences tabs with the note id), and "Reopen"
- [ ] T008 [US1] In src/gui/compare_dock.cpp add the "Listening notes" tab after Notes; Reopen calls `openCandidate(note.candidate)` and `setSideA(note.pairA)` and sets the status texts of the contract, including "The candidate's revision is missing; nothing was opened"

## Phase 3: Polish

- [ ] T009 Add the new files to the mg_core and studio source lists (src/CMakeLists.txt, src/gui/CMakeLists.txt) and the tab to the compare dock header comment
- [ ] T010 After the shared build: run the regex and the MG-504, MG-505 and MG-511 tests unchanged; record counts and the plant lines in this file
- [ ] T011 Converge: table of FR-001..FR-005, SC-001, SC-002 and AC-3 to code line and assertion, by hand

## Dependencies

T001 first; T002 and T003 before T004-T008; T004 before T005-T008; T009 with T004 and T007; T010-T011 after the shared build.
