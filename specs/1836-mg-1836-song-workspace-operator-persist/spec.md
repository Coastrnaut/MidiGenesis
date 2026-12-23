# Feature Specification: Worktree cleanup refuses to remove songs that are not backed up

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1836 (ledger AC-1, CAP-0331, owner-start): "Before a worktree cleanup removes a folder, every song listed in
the experiment song index is confirmed present in the backup by sha256, and cleanup stops with a named missing file
otherwise. Test repo_check.cleanup_requires_song_backup [fail: Cleanup removes the folder although an indexed song is
missing from the backup.]" Nearest MG-567. Dropped ACs (ledger notes): AC-3 covered by MG-690, AC-4 merged into
CAP-0344.

On main: experiment song indexes exist (MG-3456: `<entry>/songs/index.csv`, one row `path,sha256,bytes` per song, path
relative to the entry folder); the copy-only backup exists (MG-1807: files keep their relative paths under the backup
folder); worktree cleanup is done by hand (`git worktree remove`) or by the slot tool, which keeps its slots. Nothing
checks the backup before a folder is removed.

Smallest testable reading (stated because "the backup" and "worktree cleanup" are not defined in the ledger): a guarded
cleanup command takes the worktree folder and the backup folder. It finds every experiment song index under the
worktree, and for each listed song confirms that the file at the same relative path under the backup exists and has
the listed sha256. Only when every listed song is confirmed does it remove the worktree (the normal, non-forced removal).
Otherwise it removes nothing and names each missing or differing file. Song kinds: experiment songs listed in a song
index (MIDI files); songs not listed in any index are outside this check.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: Which relative path is used in the backup? → A: The song's path relative to the worktree root (the entry folder's
  path under the worktree joined with the row's path), so a backup made by `mg_evidence backup --from <worktree>` matches.
- Q: Are the listed bytes compared too? → A: Yes: a size different from the row's `bytes` counts as "sha256 differs"
  (the hash decides; the size is a quick first test).
- Q: What exit codes are used? → A: 0 removed; 1 stopped on a missing or differing song (nothing removed); 2 refused
  (bad arguments, malformed index, holdout path, overlapping or missing folders, or the normal removal refused).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Cleanup stops when a song is not backed up (Priority: P1)

The lead cleans up a finished agent worktree that holds experiment songs. One indexed song was never copied to the
backup. The cleanup stops, names that song, and the worktree stays.

**Why this priority**: the acceptance item; a removed song cannot be recovered.

**Independent Test**: a temporary repository with a worktree holding an index of 3 songs, 2 in the backup: the cleanup
exits with failure, names the third song, and the worktree folder and its files are unchanged.

**Acceptance Scenarios**:

1. **Given** one indexed song absent from the backup, **When** cleanup runs, **Then** it stops, names the song's path
   and "absent", and the worktree remains.
2. **Given** one backed-up song whose bytes differ, **When** cleanup runs, **Then** it stops, names the song and "sha256
   differs", and the worktree remains.
3. **Given** several problems, **When** cleanup runs, **Then** every problem is named, not only the first.

---

### User Story 2 - Cleanup proceeds when every song is backed up (Priority: P1)

When every indexed song is in the backup with the right hash, the cleanup removes the worktree as before.

**Why this priority**: the guard must not block a safe cleanup.

**Independent Test**: the same worktree with all 3 songs backed up: cleanup succeeds, reports 3 songs confirmed, and the
worktree is gone.

**Acceptance Scenarios**:

1. **Given** all indexed songs backed up, **When** cleanup runs, **Then** the worktree is removed and the count is
   reported.
2. **Given** a worktree with no song index, **When** cleanup runs, **Then** it reports 0 songs and removes the worktree.

### Edge Cases

- A worktree with uncommitted changes: the normal removal refuses as today; the guard never forces removal.
- A malformed index (wrong header, bad hash text): cleanup stops and names the index; nothing removed.
- A path containing "holdout" in any letter case: never entered or opened under the worktree or the backup; a worktree
  or backup folder whose path contains it is refused.
- The backup folder missing or equal to, inside or containing the worktree: refused, nothing removed.
- An index row whose path contains "holdout" or `..` makes the index malformed; that file is never opened.
- The backup is only read; the guard never copies, writes or deletes in it.
- No network, no provider; nothing outside the worktree is removed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before removing a worktree, the cleanup MUST find every experiment song index under it and check each
  listed song at the same relative path under the backup for presence and sha256.
- **FR-002**: When any listed song is absent or differs, the cleanup MUST remove nothing and MUST name every such file
  with its reason, `absent` or `sha256 differs`.
- **FR-003**: When every listed song is confirmed, the cleanup MUST remove the worktree by the normal, non-forced
  removal and report the number of songs confirmed.
- **FR-004**: A malformed index, a missing backup folder or overlapping folders MUST stop the cleanup with a named
  reason and remove nothing; when the normal removal itself refuses, that refusal is reported and nothing is forced.
- **FR-005**: Paths containing "holdout" MUST never be entered or opened; such a worktree or backup folder is refused.
- **FR-006**: The backup MUST only be read.

### Key Entities

- **Song index**: `<entry>/songs/index.csv` rows `path,sha256,bytes` (MG-3456).
- **Backup**: a folder holding copies with the same relative paths (MG-1807).
- **Cleanup report**: confirmed count, or a list of (file, absent | sha256 differs), or a refusal reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With 1 of 3 songs absent, the worktree and all its files are byte-identical after the cleanup, and the
  report names exactly that song.
- **SC-002**: With 1 song changed, the same, with reason "sha256 differs".
- **SC-003**: With 3 of 3 songs backed up, the worktree no longer exists and the report says 3 confirmed.
- **SC-004**: The backup folder is byte-identical before and after every case.

## Assumptions

- The test builds a temporary git repository and worktree with synthetic `.mid` files; no real experiment output,
  results repository or holdout is read.
- The guarded cleanup becomes the documented way to remove agent worktrees; making the lead's routine use it is a
  wording change in CLAUDE.md for the lead (named as a ruling).
- Matching by relative path (not by hash anywhere in the backup) is the smallest reading; a backup with renamed files
  fails and needs a later id.
