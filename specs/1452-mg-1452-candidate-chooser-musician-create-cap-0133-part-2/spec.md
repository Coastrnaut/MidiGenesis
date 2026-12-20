# Feature Specification: A re-imported MIDI file becomes a candidate against the version it came from

**Feature Branch**: `feat/g-candidate-chooser`

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-1452 (CAP-0133 part 2, candidate chooser, musician: create). AC-3: Re-importing an
edited MIDI file creates a candidate against the revision it was exported from, with diff counts per category (notes
added, removed, changed; controllers; tempo), and never overwrites the current revision. Test
core.candidate.reimport_against_origin."

## Clarifications

### Session 2026-12-20

Resolved with reversible defaults under the standing autonomy rule, no owner question.

- Q: How are tracks of the file matched to tracks of the origin when counting? → A: By position, as both are read by the
  same MIDI reader (the origin through its own MIDI export), so names and roles the file cannot hold do not count.
- Q: When is a note "changed" rather than removed and added? → A: Same track, start tick and pitch with a different
  length or velocity; notes are paired one to one in start, pitch order, and leftovers count as added or removed.
- Q: What counts as a controller event? → A: Every control event of a track (controllers, program changes, pitch bend,
  aftertouch), compared by track, tick, type and values; a moved or changed event counts as one removed plus one added.
- Q: How are tempo changes counted? → A: Over the tempo map: an event at a tick with a new value, a new tick or a tick
  that disappeared each count as one tempo change.
- Q: What is the draft branch called? → A: `reimport/<file stem>`, then `reimport/<file stem>-2`, `-3`, ... when taken.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Bring an edited MIDI file back as a candidate (Priority: P1)

A musician exported a version of the song as MIDI, edited the file in another program and brings it back. The edit
arrives as a candidate prepared on the exact version that was exported, next to the song, so the musician can compare
and choose it. The song's current version does not move.

**Why this priority**: it is the whole capability; without it a re-import replaces the current version (MG-1392
behaviour) and the musician cannot choose.

**Independent Test**: export version A, add a later version B on main, edit the file (add, remove and change notes, add
a controller, change the tempo), re-import it, and check that main's head is still B, a new candidate version exists
whose parent is A, and the counts match the planted edits.

**Acceptance Scenarios**:

1. **Given** a song whose main branch has moved on since version A was exported, **When** the edited file is
   re-imported against A, **Then** a candidate version is stored on a new draft branch that starts at A, main's head
   and every other branch's head are unchanged, and the result names A as the origin.
2. **Given** a file with 2 notes added, 1 removed, 1 changed, 1 controller event added and 1 tempo change, **When** it
   is re-imported, **Then** the result reports notes added 2, removed 1, changed 1, controllers added 1, removed 0,
   tempo changes 1.
3. **Given** the export manifest written beside the file by the candidate export, **When** no origin is given, **Then**
   the origin is the version the manifest names.

### User Story 2 - Nothing changed or nothing to compare (Priority: P2)

**Independent Test**: re-import the unedited export, and re-import with an unknown origin.

**Acceptance Scenarios**:

1. **Given** the unedited exported file, **When** it is re-imported, **Then** it is refused as unchanged and nothing is
   stored.
2. **Given** no origin and no manifest, or an origin that is not a version of this song, **When** it is re-imported,
   **Then** it is refused with a code that names the missing origin and nothing is stored.

### Edge Cases

- The file cannot be read as MIDI: refused with the existing import read code; nothing stored.
- The origin version holds locks: refused, because a MIDI file holds no locks and a candidate would silently drop them.
- Two re-imports of different edits against one origin give two separate candidates on two draft branches.
- Track names, colours, roles and articulations that a MIDI file cannot hold are taken from the origin version as in
  MG-1392; they are not counted as differences.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Re-importing MUST store the file's music as a new version on a new draft branch whose start is the origin
  version, recorded as a file import by the person, and MUST NOT move the head of any existing branch.
- **FR-002**: The origin MUST be the version the person names (version id, branch or named version), or, when none is
  named, the version recorded in the export manifest `<file stem>.manifest.json` beside the file (member `revision`). A
  manifest whose member `workspace` names another song, or that cannot be read, gives no origin.
- **FR-003**: The result MUST report, against the origin: notes added, notes removed, notes changed (same track by position,
  start and pitch with a different length or velocity), controller events added and removed, and tempo changes (tempo events
  added, removed or changed), plus the origin, the new branch and the new version.
- **FR-004**: A file with the same music as the origin's own MIDI export MUST be refused as unchanged; a missing or
  unknown origin, an unreadable file and an origin with locks MUST be refused with their own codes; a refusal stores
  nothing.
- **FR-005**: The draft branch MUST be named `reimport/<file stem>`, or `reimport/<file stem>-N` with the smallest
  N >= 2 that is free in the song.
- **FR-007**: Only the file name and the SHA-256 of its bytes MUST be recorded with the version (as in MG-1392); the
  folder and the full path are never stored.
- **FR-006**: The existing MG-1392 re-import that commits on a branch MUST keep its behaviour and output.

### Key Entities

- **Re-import candidate**: origin version, draft branch, candidate version, source file name and SHA-256, the category
  counts.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted case, main's head and every branch head are byte-identical before and after the re-import.
- **SC-002**: Every category count equals the planted edit count (6 of 6 categories).
- **SC-003**: Each planted refusal (unchanged, no origin, unknown origin, locked origin, unreadable file) stores nothing:
  the branch list and history are unchanged.

## Assumptions

- "Candidate" means a version on its own draft branch that the person can compare and promote with the existing
  candidate promotion; promotion is not part of this feature.
- The export manifest of MG-510 is the record of "the revision it was exported from"; a file without one needs a named
  origin.
- Fixtures are synthetic, written for this test; no existing song is used.
