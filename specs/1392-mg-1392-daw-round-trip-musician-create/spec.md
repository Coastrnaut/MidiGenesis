# Feature Specification: From MidiGenesis to a DAW and back as a new version

**Feature Branch**: `feat/b1000-io-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1392 (CAP-0102): (AC-1) for a `midi-export` folder, the REAPER import script produces a schema 2 report that the
exact comparator accepts: every exported track is its own REAPER track with its name, note count, tempo map and metre.
(AC-2, repeated as AC-3) Importing a MIDI file that was edited in a DAW creates a new workspace revision, not a replacement of
the song, whose provenance records the source file name, its SHA-256 and the actor "import", and the previous revision stays
reachable.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: AC-1 needs a report made by REAPER, but no test may need REAPER; what is built? â†’ A: Preparing a whole export folder, and the exact comparison of a fresh
  export against a hand-written report. The report of a real run stays open and is written down as open (Assumptions).
- Q: Is the new version made by the existing import command or a new one? â†’ A: A new command. The existing import always makes a new song, and its behaviour must not
  change (FR-007).
- Q: What happens to the locks of a song when a MIDI file is imported? â†’ A: The import is refused when any lock exists. A MIDI file cannot show that locked
  notes were kept, so the safe answer is to keep the song as it is.
- Q: May the import override locks with an explicit option? â†’ A: No. The person removes the locks first, which is its own recorded step.
- Q: What does the recorded file name contain? â†’ A: Only the last part of the path, never a folder, so no home folder enters the history.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Bring a DAW edit back as a new version (Priority: P1)

A musician exports a song, changes it in a DAW, saves the MIDI file and imports it into the same song. The song gets a new
version marked as an import. The earlier version is still there.

**Why this priority**: today an import always makes a separate new song, so the history of the piece is cut in two.

**Independent Test**: make a song workspace, export it, change one note in the file, import it and read the history.

**Acceptance Scenarios**:

1. **Given** a song with one version, **When** an edited MIDI file is imported into it, **Then** the history has one more version
   on the same branch, whose parent is the earlier one, and the song now holds the edited notes.
2. **Given** that new version, **When** its details are read, **Then** they show the author `import`, the source file's name and the
   SHA-256 of its exact bytes, and no folder path.
3. **Given** the same song, **When** the earlier version is opened or exported, **Then** it has its original author and its
   original content.
4. **Given** a file equal to what the song's current version exports, **When** it is imported, **Then** nothing is stored and the
   message says that the file holds no change.

### User Story 2 - Check a whole export folder in REAPER (Priority: P2)

An operator who has REAPER points the existing import check at an export folder. The folder's files are copied beside a list of
their fingerprints, imported one by one, and compared with the files note by note.

**Why this priority**: the check exists, but the operator must prepare its input list and fingerprints by hand.

**Independent Test**: prepare an export folder without REAPER and compare it with a made-up report of that import, then with
changed copies of the report.

**Acceptance Scenarios**:

1. **Given** an export folder, **When** the check is prepared, **Then** its run folder holds the song file, every stem, their
   SHA-256 values, the file version and one job per file, and no listed input is named by an absolute path.
2. **Given** a report in which every exported track is its own track with the right name, notes, tempo and metre, **When** it is
   compared with a fresh export, **Then** it agrees.
3. **Given** a report in which all tracks were merged into one, or a track has another name, or the metre differs, **When** it is
   compared, **Then** the comparison fails and names the difference.

### Edge Cases

- The song has locked tracks, notes, chords, sections or regions: the import is refused before anything is stored, because a MIDI file cannot
  carry locks. The message says to unlock first or to import the file as a new song.
- The file cannot be read, or is not a MIDI file: refused; the song is unchanged.
- The song is open in another session: refused, as for every other command that changes a song.
- The file has no title or another title: the song keeps its own title.
- The song came from a written plan: the plan is kept for reference and marked as no longer matching, as after any manual edit.
- Two people import at once, or the branch moved on: the import is made against the current version under the song's own lock, so
  no version is lost.
- REAPER is not installed: preparing works and says so; the import step reports that it did not run. Nothing is downloaded.
- An export file has changed since the export: preparing refuses it and names the file.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One command MUST import a MIDI file into an existing song as a new version of a named branch (default: the main
  branch), with the branch's current version as its parent.
- **FR-002**: The new version MUST record the author `import`, the source file's name without its folder, and the SHA-256 of the
  source bytes. It MUST NOT be recorded under the author of the earlier version.
- **FR-003**: The earlier version MUST stay unchanged and reachable, and undo MUST bring it back.
- **FR-004**: The import MUST be refused, with nothing stored, when the song holds any lock, when the file cannot be read as MIDI,
  or when the file holds no change against the current version's own export.
- **FR-005**: The song's title and intent constraints MUST be kept; an attached plan MUST become detached with a reason.
- **FR-006**: The command MUST list what the file could not carry over or what was read differently, as the existing import does.
- **FR-007**: The existing import into a new song MUST keep its behaviour and output.
- **FR-008**: The REAPER check MUST accept an export folder and prepare the run folder from it: copies of the song file and every stem, their
  SHA-256, the file version and the job list. Each copy MUST be checked against the SHA-256 recorded in the export.
- **FR-009**: Preparing MUST work without REAPER, and no build, test or gate may need REAPER. The result MUST never be
  reported as an import when REAPER did not run.
- **FR-010**: The exact comparison MUST accept a matching report of a freshly made export and MUST reject merged tracks, a wrong track
  name and a wrong metre.
- **FR-011**: The source file and the exported folder MUST NOT be changed.

### Key Entities

- **Imported version**: a song version with author `import`, the source file's name and SHA-256, and the earlier version as
  parent.
- **Run folder**: the prepared inputs, their fingerprints, the job list and, after a REAPER run, one report per file.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After an import into a song with N versions, the song has N+1 versions and all N earlier ones open with unchanged
  content.
- **SC-002**: 100% of imported versions show author, file name and SHA-256; none shows a folder path.
- **SC-003**: Every planted difference (merged tracks, name, metre) is found; the matching report gives 0 differences.
- **SC-004**: An operator prepares a whole export folder with one command and no hand-written list.

## Assumptions

- **What the acceptance text asks that a test cannot show.** Only REAPER can produce a real report, and no test may need REAPER.
  The automatic test therefore uses a report written by hand for a fresh export. It shows that preparing and comparing work; it
  does not show that REAPER imports the file. That part of AC-1 stays open until the owner's REAPER run. No DAW test is claimed.
- REAPER asks once how to import files with several tracks. The owner answers it as the DAW guide says; if tracks are merged because of
  another answer, the comparison reports it.
- AC-2 and AC-3 have the same text and are treated as one requirement.
- A MIDI file holds notes, controls, names, tempo, metre, keys and markers. Track roles, articulations and the mute flag are not in it; the
  new version holds what the file holds, and the earlier version keeps the rest.
- The import acts for the person at the keyboard. `import` names how the content arrived.
