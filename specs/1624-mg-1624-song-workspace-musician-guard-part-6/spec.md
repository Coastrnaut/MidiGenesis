# Feature Specification: Rescuing a song into one file says what is left behind

**Feature Branch**: `feat/spec-ahead-4` | **Created**: 2026-12-22 | **Status**: Draft
**Input**: MG-1624 (CAP-0225 AC-6): rescuing a project file warns that workspace-only history and drafts are not kept. Test
`backlog.cap_0225.ac06_rescue_warns_what_is_lost`.

**On main**: the rescue export (`midigenesis_ws export DIR --out song.mgproj`, also `.mid` and `.json`; the studio command family's
`snapshot --out`; the studio's recovery dialog "Export...") writes one version's music and reports only its size. Nothing says that the
earlier versions, the drafts and other branches, and pending proposals stay only in the workspace. The whole-song archive (`.mgarchive`)
keeps everything and is not affected.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Where does the note go on the command line? â†’ A: The text goes to the error stream (as the MIDI export report does), so standard output
  stays the same; with --json the counts are a `not_kept` object in the result
- Q: Should the export ask for confirmation first? â†’ A: No: the export only reads and writes a copy; a warning is enough and keeps scripts
  working. The studio dialog shows the note before the file is chosen (split)
- Q: What counts as "other versions"? â†’ A: Every stored version except the exported one, across all branches; branches are counted apart from
  main (drafts and others), and pending proposals are those waiting for review

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person knows what a one-file rescue leaves behind (Priority: P1)

A musician's workspace is damaged. They rescue the song into a project file. The rescue says, in plain words and with numbers, that the
file holds only this version's music and that, for example, 23 earlier versions, 2 drafts and 1 pending proposal stay only in the workspace,
and that a whole-song archive keeps them.

**Why this priority**: a person who thinks the project file is the whole song may delete the workspace and lose its history.

**Independent Test**: a workspace song with several versions, one draft branch and one pending proposal is exported to a project file; the
note names each count; a song with one version and no drafts gets a note that nothing else is left behind.

**Acceptance Scenarios**:

1. **Given** a song with 4 versions on main, 1 draft branch and 1 pending proposal, **When** it is exported to a project file, **Then** the
   rescue note says 3 earlier versions, 1 draft or other branch and 1 pending proposal are not in the file, and names the archive as the way
   to keep them.
2. **Given** the same song, **When** it is exported to a MIDI file or a score text, **Then** the same note appears.
3. **Given** a song with one version and nothing else, **When** it is exported, **Then** the note says nothing else is left behind.
4. **Given** the same song, **When** it is exported as a whole-song archive, **Then** no such note appears.
5. **Given** an export asked for machine-readable output, **When** it runs, **Then** the counts appear as named fields beside the text.

### Edge Cases

- A refused export (bad path, existing file) writes nothing and shows no note.
- Exporting an earlier version (not the head): the note counts versions after it too ("other versions").
- A read-only workspace (open elsewhere) still exports, with the note.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every one-version export (project file, MIDI, score text) MUST report what stays only in the workspace: the number of other
  versions (each stored version counted once, even when several branches share it), of drafts and other branches, and of pending proposals.
- **FR-002**: The note MUST say that a whole-song archive keeps them.
- **FR-003**: When nothing is left behind the note MUST say so; it is never silent.
- **FR-004**: The whole-song archive export MUST NOT carry the note.
- **FR-005**: The exported bytes MUST be unchanged; only the report changes. Stored workspaces are untouched (the export opens read-only).

### Key Entities

- **Rescue note**: the counts of other versions, drafts and other branches, and pending proposals, plus one plain sentence.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted song, the note's three counts equal the song's real counts (3, 1, 1) in 3 of 3 one-version formats.
- **SC-002**: The exported file is byte-identical to today's export of the same version.
- **SC-003**: Planted faults (note missing; counts off by one; note on the archive) make the test fail.

## Assumptions

- Song kinds: workspace songs (a classic .mgproj has no history or drafts, so it has nothing to warn about).
- "Rescuing a project file" means exporting one version of a workspace song to a single file; the archive is the full rescue.
- The studio's recovery dialog "Export..." and "Export song" show the same note: a src/gui change, a split for the studio window slot.
- Offline; no provider calls or spend; no metric registry rows.
