# Tasks: MG-492 Transcript controls

**Input**: specs/492-mg-492-transcript-controls/ (plan, spec, data-model, contracts/transcript-controls.md, research)
**Tests**: required (constitution V), written first.

## Phase 1: Setup

- [X] T001 Confirm MG-491 (vault, DPAPI cipher, migration 0004) is committed and the gui test glob links mg_gui (tests/CMakeLists.txt)

## Phase 2: Foundational (tests first)

- [X] T002 Declare TranscriptPort, DirectTranscriptPort, QueuedTranscriptPort, workspaceExportExclusions() and exportExclusionReason() in include/midigenesis/workspace/transcripts.h
- [X] T003 Declare mg::gui::TranscriptControlsDialog in src/gui/transcript_controls.h per contracts/transcript-controls.md (object names transcriptKeepCheck, transcriptRetentionSpin "1..365", transcriptApplyButton, transcriptTable, transcriptDeleteButton, transcriptDeleteAllButton, transcriptPurgeButton, transcriptInfoLabel, transcriptStatusLabel)
- [X] T004 [P] Write tests/gui/test_transcript_controls.cpp (defaults, apply, metadata list without decrypt, delete selected/all/expired with confirm yes/no, keyboard and accessible names, info text, read-only, deletion keeps versions/candidate/audit/music on a SQLite workspace)
- [X] T005 [P] Extend tests/core_standalone/transcript_vault_check.cpp for the direct and queued ports and the exclusion list
- [X] T006 Link mg_workspace_qt for test_transcript_controls in tests/CMakeLists.txt; record red phase in .autonomy/evidence/MG-492/red-phase-build.log

## Phase 3: User Story 1 - see and change what is kept (P1)

- [X] T007 [US1] Implement the ports and exclusion list in src/workspace/transcripts.cpp
- [X] T008 [US1] Implement settings display/apply, info and status text and accessibility in src/gui/transcript_controls.cpp

## Phase 4: User Story 2 - delete safely (P1)

- [X] T009 [US2] Implement the metadata table, confirmations and the three delete actions in src/gui/transcript_controls.cpp

## Phase 5: Polish

- [X] T010 Add a Tools-menu action that opens the dialog with the studio's workspace port when one exists (src/gui/mainwindow.cpp, src/gui/mainwindow.h); add capability-map rows in docs/round3/ux/capability-map.md
- [X] T011 docs/round3/research/mg-492-transcript-controls.md (S454, S337 reused); section in docs/guides/provider-operations.md; feature map entry
- [X] T012 Release build -j 16, targeted ctest (incl. governance ux/workspace_access), core-only build and ctest; logs in .autonomy/evidence/MG-492/
- [X] T013 Commit MG-492 scoped

## Dependencies

T001 -> T002/T003 -> T004/T005 [P] -> T006 (red) -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 -> T013.

## Implementation strategy

MVP = US1 (settings and explanation). US2 adds safe deletion.
