# Tasks: Browse and audition history without disturbing playback (MG-2479)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/revision-audition.md

**Test regex**: `^backlog\.r8_206\.` (new) plus the rerun `^core\.workspace_revision_restore`

## Phase 1: Setup

- [ ] T001 Read include/midigenesis/workspace/revision_restore.h (`previewRestore`) and service.h (`snapshot`, `snapshotAt`, `history`, `undoState`, `branches`) to confirm the reads the contract uses

## Phase 2: Foundational

- [ ] T002 Create include/midigenesis/workspace/revision_audition.h with `PlaybackPosition`, `Audition`, `AuditionEnd`, `BrowseState`, `beginAudition`, `endAudition`, `browseState`, `sameBrowseState` exactly as in contracts/revision-audition.md (mg_core, no Qt)
- [ ] T003 Implement `browseState` and `sameBrowseState` in src/workspace/revision_audition.cpp: head token, branch id, undo depth, position, the branch's version count and every branch head (FR-001 "nothing written")

## Phase 3: User Story 1 - Browse while playing (P1)

**Independent test**: `backlog.r8_206.ac01_browse_keeps_playback_and_song`

- [ ] T004 [US1] In tests/core_standalone/revision_audition_check.cpp: a MemoryWorkspaceStore workspace with 4 versions; record `browseState` with position {1920, playing}; call `history` and `previewRestore` on versions 1..3; assert `sameBrowseState` and no new checkpoint or decision (SC-001)
- [ ] T005 [US1] Same file: planted browse A (calls `restoreVersion` on one previewed version) and planted browse B (returns position {0,false}); each must make `sameBrowseState` false (`backlog.r8_206.ac01_planted_browse_rejected`, SC-003)

## Phase 4: User Story 2 - Audition through the transport (P1)

**Independent test**: `backlog.r8_206.ac02_audition_prior_version`

- [ ] T006 [US2] Implement `beginAudition` in src/workspace/revision_audition.cpp: verified `snapshotAt(target)`, label "Listening to version N of <branch>, saved <UTC>" (" (the current version)" when the target is the head), `resumeAt = now`; errors as in FR-004; writes nothing
- [ ] T007 [US2] Implement `endAudition`: reads the head at end time, returns its score and `resumeAt`
- [ ] T008 [US2] In the check: audition version 2 of 4 gives version 2's score and label; the song, head and undo depth are unchanged; a commit made during the audition is the head `endAudition` returns; an unknown id is refused with ws.restore.unknown; auditioning the head says "(the current version)"; the same browse and audition on a read-only service succeed and write nothing (edge case)
- [ ] T009 [US2] Planted audition that commits the target envelope into the song must fail the before/after comparison (`backlog.r8_206.ac02_planted_audition_rejected`)

## Phase 5: Polish

- [ ] T010 Register `revision_audition_check` in tests/workspace_alternatives.cmake beside `workspace_revision_restore_core_check` with the four `backlog.r8_206.*` tests (PASS_REGULAR_EXPRESSION on each case's OK line); re-configure (new source); build mg_core_tests through the build token; run `^backlog\.r8_206\.` and `^core\.workspace_revision_restore`

## Split MG-2479-gui (studio window slot, not in this feature)

- History window Listen / Stop listening in src/gui/mainwindow.cpp (`restoreVersionInteractive` ~944); the transport (src/gui/global_transport_bar.*) plays `Audition::score` and returns to the song at `resumeAt`.

## Dependencies

T001 → T002 → T003 → US1 (T004-T005); T006-T007 → US2 (T008-T009); T010 last. US1 and US2 share the source file, so they are serial.
