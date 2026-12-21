# Feature Specification: Song import keeps the source track of every part (MG-2177)

**Feature Branch**: `feat/g-workspace` (group branch; spec folder `specs/2177-mg-2177-song-import-system-persist`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: Ledger MG-2177 "song import, system: persist" (source CAP-0541; R-IDEA-10149; NA-0393). AC-1: Song import keeps a
map from each composition track to its source SMF track, and findings such as a hanging note name the exact source track
when the mapping is unique. Test `backlog.cap_0541.ac01_import_map_names_source_track` [fail: the finding names the
composition track index instead of the SMF source track].

## Background

A Standard MIDI File (SMF) track can hold several MIDI channels. On import each SMF track is split by channel into one or
more song tracks (parts), so the song's part numbers differ from the file's track numbers. Import problems such as a
note-on without a note-off are reported by file track, but the inspector's `note.hanging` finding today matches the
problem to a song note by time across every part, and the person sees a song part with no link back to the file track that
holds the fault. When two parts have a matching note the finding cannot place it at all.

## Clarifications

### Session 2026-12-20

Autonomous run; each answer is a reversible lead default (CLAUDE.md, work autonomously).

- Q: Does keeping the map need a new workspace database migration? → A: No. The source track is saved inside the song
  document the workspace already stores; the workspace schema number is unchanged.
- Q: When the song carries the map but no part of the warning's file track matches, does the finding fall back to the old
  search across every part? → A: No. It names the source track and no part (FR-006); a fallback could name a wrong part.
- Q: Does a changed source track count as a change between two versions of a song? → A: Yes, as part of the existing
  "source" field difference (the version diff and chart refresh already compare a part's source route).
- Q: For a song without the map (made or saved before the feature), how does `note.hanging` behave? → A: Exactly as
  before (search across every part), plus the source track number from the warning when it has one.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A hanging-note finding names the file track it came from (Priority: P1)

A musician imports a MIDI file whose third track has a note-on without a note-off. The inspector reports `note.hanging`
and says which track of the file holds the note (its 1-based number and its name), as well as the song part it became.

**Why this priority**: This is the whole acceptance of MG-2177: the person must be able to find and fix the fault in the
file or tell its author which track is broken.

**Independent Test**: `backlog.cap_0541.ac01_import_map_names_source_track` imports a planted file and checks the finding.

**Acceptance Scenarios**:

1. **Given** a format 1 file whose track 3 (named "keys") holds one note-on without a note-off, **When** it is imported
   and inspected, **Then** the `note.hanging` finding names source track 3 "keys" (0-based index 2 in its data) and
   locates the note on the song part made from that track.
2. **Given** a file where another track has a note starting at the same tick that also runs to its part's end, **When**
   it is imported and inspected, **Then** the finding still locates exactly the note of the faulty file track (the match
   is restricted to the parts made from that file track), where before the feature it was ambiguous.
3. **Given** a file track split into two parts (two channels) that both have a candidate note, **When** inspected,
   **Then** the finding names the source track but does not pick a part (the mapping is not unique), as today.

---

### User Story 2 - The map is kept with the song (Priority: P2)

The source track of every imported part is saved with the song, so a song reopened from its project or workspace still
knows which file track each part came from.

**Why this priority**: "persist": the link must survive save and reopen, not only the import run.

**Independent Test**: The same test saves the imported song, loads it back and checks the map is unchanged, and checks a
song with no source tracks keeps its exact saved bytes.

**Acceptance Scenarios**:

1. **Given** an imported song, **When** it is saved and loaded again, **Then** every part keeps its source track number.
2. **Given** a song made without import (or saved before this feature), **When** it is saved, **Then** its bytes are
   identical to before (no new field is written), and an old project loads unchanged.

### Edge Cases

- A named empty file track kept as an empty lane (MG-3581 `keepEmptyLanes`) records its file track too.
- A format 0 file: every part comes from file track 0.
- The conductor track (track 0 of a format 1 file) makes no part; nothing maps to it unless it holds notes.
- A saved source track that is not an integer, negative or above 65535 is refused on load with a schema range error.
- An edit that copies or merges parts keeps the field as data only; nothing recomputes it after import.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Song import MUST record, for every song part it creates, the 0-based index of the file track the part came
  from.
- **FR-002**: The import report MUST expose the map from each created part to its file track, so a reader of the report
  needs no second pass over the file.
- **FR-003**: The song file format MUST save the source track of a part only when it is set, so songs without one keep
  their bytes; loading MUST accept songs with and without it, and refuse a value outside 0..65535.
- **FR-004**: The `note.hanging` finding MUST, when the song carries the map, look for the hanging note only among the parts
  made from the warning's file track.
- **FR-005**: The `note.hanging` finding MUST name the source track by 1-based number and by name (when the file track has
  a name) in its message and in its extra data (`source_track` index, `source_track_name`), whenever the warning names a
  file track, and keep the existing `smf_track` field.
- **FR-006**: When the restricted match finds no part or more than one, the finding MUST still name the source track and
  MUST NOT name a song part.
- **FR-007**: A song without the map MUST be inspected as before (search across every part); a difference in a part's
  source track MUST be reported as a "source" difference between two versions.
- **FR-008**: Everything stays in the Qt-free core; existing `.mgproj` import and export keep working.

### Key Entities

- **Source track**: the 0-based index of the file track an imported part was read from; -1 (absent) when not imported.
- **Import track map**: in the import report, one entry per created part: part id, file track index, file track name.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted file, 100% of `note.hanging` findings name the correct file track number and name.
- **SC-002**: On the planted ambiguous-across-tracks file, the finding locates exactly one note where the previous rule
  located none.
- **SC-003**: Every existing song fixture without import keeps byte-identical saved output.
- **SC-004**: An imported song saved and reopened keeps 100% of its part-to-file-track links.

## Assumptions

- File track numbers shown to a person are 1-based; stored indices are 0-based, as the existing `smf_track` field.
- Imported songs gain a new saved field, as MG-3591 did for the source route; that is an intended change of the import
  output only, not of any song made otherwise.
- The source track is plain data after import: edits do not maintain it.
- The planted fixture is synthetic and built inside the test; no copied music.
