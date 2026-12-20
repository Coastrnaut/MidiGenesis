# Feature Specification: Older songs and portable archives open unchanged in a later build

**Feature Branch**: `feat/g008-workspace`

**Created**: 2026-12-19

**Status**: Draft

**Input**: MG-1834 (ledger acceptance, verbatim): "AC-1: open older project later build: same notes and MIDI, or clear
refusal. Test backlog.cap_0329.ac01_open_older_project_later_build [fail: opens with notes silently changed] | AC-2: open
portable archive second machine: archive opens with matching canonical hashes or clear refusal. Test
backlog.cap_0329.ac02_open_portable_archive_second_machine [fail: archive opens with changed hashes and no refusal]"

## Clarifications

### Session 2026-12-19

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: Which older stored format is tested? → A: Format version 1 (the oldest embedded one), so the open runs every later
  format step; the same song copied from a current-format file is the source of truth.
- Q: Which MIDI file is compared? → A: The standard MIDI file this build exports by default for each version's notes;
  source and opened bytes must be identical.
- Q: How is the "notes silently changed" failure planted? → A: The check's comparison is run once on a version whose
  pitch was changed in memory after opening; it must report the mismatch (proves the comparison can fail).
- Q: Does a changed byte inside the archive's song data count, or only the manifest? → A: Both are covered: one byte of
  the stored song data (checksum mismatch) is the acceptance case; the manifest case stays with MG-354's tests.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song saved by an older build opens with the same music (Priority: P1)

A musician made a song months ago with an older MidiGenesis. They open it in today's build. Every version of the song has
exactly the same notes as before and exports exactly the same MIDI file. If today's build cannot open it safely (it was
written by a newer build), it says so plainly and leaves the file untouched.

**Why this priority**: silently changed notes in an old song is the failure the acceptance names.

**Independent Test**: build a song workspace in the layout of the first stored format from the embedded format steps,
holding several versions of a real song; open it with this build; compare every version's notes (score hash) and MIDI
bytes with the source.

**Acceptance Scenarios**:

1. **Given** a song saved in the oldest stored format with three versions, **When** it is opened in this build, **Then**
   every version's score hash and its exported MIDI bytes equal the source's.
2. **Given** a song stored in a format newer than this build, **When** it is opened (writable or read-only), **Then** it
   is refused with the "newer schema" error and a plain message, and the file is byte-for-byte unchanged.
3. **Given** a project file (.mgproj) from the classic editor, **When** it is opened and imported into a song workspace,
   **Then** the imported version's notes and MIDI bytes equal those of the project file as read.

---

### User Story 2 - A portable archive opens on another machine with the same music (Priority: P1)

A musician exports a song as a portable archive and opens it on a second computer (another folder, another path). Every
version opens with the same canonical hashes and the same MIDI. If the archive was altered on the way, it is refused
plainly and nothing is created.

**Why this priority**: archives are how songs move between machines; a silently changed archive breaks trust.

**Independent Test**: export a song with several versions and a second branch; import it into a folder under a
different root; compare every version's canonical hashes and each branch head's MIDI bytes; flip one byte of a copy and
import again.

**Acceptance Scenarios**:

1. **Given** an archive exported from a song with versions on two branches, **When** it is imported under a different
   root, **Then** every version has the same content and score hashes and each branch head exports the same MIDI bytes.
2. **Given** a copy of the archive with one byte of the stored song database changed, **When** it is imported, **Then**
   the import is refused with a clear error and no target folder is left behind.

### Edge Cases

- An older song whose migration cannot write its safety copy is refused with the file unchanged (MG-352, already tested).
- A read-only open of an older song is refused without a copy (MG-352, already tested).
- An archive with a changed manifest only (not the data) is also refused.
- The target folder of an import already exists: refused, never overwritten (MG-354, already tested).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Opening a song stored in an older format MUST give every version the same score hash and the same exported
  standard MIDI bytes as the song had when it was written.
- **FR-002**: Opening a song stored in a newer format MUST be refused (writable and read-only) with the newer-schema error
  and a plain message, changing no byte of the file.
- **FR-003**: Importing a classic project file MUST give a version whose notes and MIDI bytes equal the project as read.
- **FR-004**: Importing a portable archive into another folder (another root path) MUST give every version the same
  content hash and score hash as the source and each branch head the same MIDI bytes.
- **FR-005**: Importing an altered archive MUST be refused with a clear error (an archive error code and a plain
  message) and leave no target folder.
- **FR-006**: The two acceptance tests MUST fail when notes are changed on open (planted: a score altered after the
  open is detected by the comparison).

### Key Entities

- **Older song file**: a workspace database at an earlier stored-format version with real versions of a song.
- **Portable archive**: one file with the song snapshot and its manifest (MG-353).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of versions of the older song match in score hash and MIDI bytes after opening
  (test `backlog.cap_0329.ac01_open_older_project_later_build`).
- **SC-002**: The newer-format song is refused in both modes with 0 bytes changed.
- **SC-003**: 100% of versions of the archived song match in content and score hash on the second root, and every branch
  head matches in MIDI bytes (test `backlog.cap_0329.ac02_open_portable_archive_second_machine`).
- **SC-004**: The altered archive is refused and 0 target folders remain.

## Assumptions

- "Older project" covers the older stored workspace format (oldest embedded version) and the classic .mgproj project
  file; there is one .mgproj format version today, so no older .mgproj exists to test.
- "Second machine" is simulated by a different root folder and path in the same process; no network or second computer
  is used.
- These are proof tests over MG-352, MG-353/354 and MG-333; a product change is made only if a test reveals a defect.
- Merged backlog id MG-1957 (cadence coverage after plan migration) is not carried here: carriage waits for the
  mg_ledger merged-state tooling (MERGE-PLAN step 1).
