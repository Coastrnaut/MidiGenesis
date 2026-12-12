# Feature Specification: Leave muted tracks out of the exported song file

**Feature Branch**: `feat/b1000-io-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1390 (CAP-0100, R-IDEA-6442): `midigenesis midi-export --exclude-muted` leaves muted tracks out of the full
song file as well as the stems, `stems.json` records each excluded track with reason "muted", and the DAW import checklist
no longer lists muted tracks as a known limitation.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Is the muted track removed from the song file, or kept there as an empty, named track? â†’ A: Removed. "Leaves out" means the track is not
  there (FR-001); an empty named track would still be a track in the DAW.
- Q: Does `stems.json` get a new format number? â†’ A: No. Nothing is added or renamed. The recorded option and the song track count tell a
  reader which case it has.
- Q: Which reason does a track get that is both muted and empty? â†’ A: `muted` with the option, `empty` without it, because AC-1 asks that each track
  the option removes is recorded as muted.
- Q: What happens when every track with music is muted? â†’ A: The export is refused before anything is written (FR-005), with the existing
  "nothing to export" refusal.
- Q: Does the number in a stem's file name change? â†’ A: No. It stays the track's place in the project, so existing stem names do not move.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Take only the sounding tracks to the DAW (Priority: P1)

A musician mutes a track they have set aside, exports with `--exclude-muted`, and imports the song file. The set-aside track
is not there.

**Why this priority**: today the option removes the stem but leaves the same track in the song file, so the two parts of one
export disagree.

**Independent Test**: export a small song with one muted track, with and without the option, and read the files back.

**Acceptance Scenarios**:

1. **Given** a song with a muted track, **When** it is exported with `--exclude-muted`, **Then** neither the song file nor
   the stems folder holds that track, and `stems.json` lists it as excluded with reason `muted`.
2. **Given** the same song, **When** it is exported without the option, **Then** every file is the same, byte for byte, as
   before this feature, and the muted track is in both the song file and the stems.
3. **Given** an export made with the option, **When** the musician reads its import checklist, **Then** the number of tracks
   to expect is the number of tracks really in the song file, and the excluded track is shown as excluded.

### User Story 2 - A guide that matches the export (Priority: P2)

A musician reads the import guide before exporting and is not told about a limitation that no longer exists.

**Why this priority**: a stale limitation makes people work around a problem that is gone.

**Independent Test**: read the guide's list of known limitations.

**Acceptance Scenarios**:

1. **Given** the import guide, **When** its known limitations are read, **Then** none says that muted tracks stay in the song
   file.

### Edge Cases

- Every track with music is muted and the option is given: the export is refused with a message that says so; nothing is
  written.
- A muted track is also empty: it is left out of the song file and its reason is `muted`, because the option is what removed
  it.
- An empty track that is not muted: unchanged; it stays in the song file and has no stem (reason `empty`).
- A muted track lies between two others: the remaining tracks keep their order, and `index` in `stems.json` and the number in
  a stem's file name still give the track's place in the project, not its place in the song file.
- The muted track is the longest: the song file keeps the project's full length, so song file and stems still end together.
- Two notes of the same key overlap on a track that is left out: no message about that track is printed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With `--exclude-muted`, the full song file MUST hold no muted track: not its name, notes, controls or articulation
  keys.
- **FR-002**: With `--exclude-muted`, `stems.json` MUST record every muted track as excluded with reason `muted`, and its song
  track count MUST equal the number of tracks in the song file.
- **FR-003**: Without the option, every exported file MUST stay byte-identical to the export before this feature.
- **FR-004**: Song file, stems and clips of one export MUST hold the same content for each track that is kept, and the song
  file MUST end at the same time as the stems.
- **FR-005**: The export MUST be refused, with nothing written, when the option leaves no track with notes or controls.
- **FR-006**: Messages about notes changed while writing MUST name only tracks that are in the written song file.
- **FR-007**: The import guide and the export guide MUST describe the option as it works now and MUST NOT list muted tracks as
  a known limitation.
- **FR-008**: The project itself MUST NOT change.

### Key Entities

- **Production export**: one folder with the song file, the stems, optional clips, `stems.json` and the import checklist.
- **Excluded track**: a project track without a stem, with the reason `empty` or `muted`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In an export with the option, 0 muted tracks are found in the song file and 0 in the stems.
- **SC-002**: For an export without the option, 100% of the files are byte-identical to those made before the feature.
- **SC-003**: The expected track count printed in the checklist equals the count found by reading the song file.

## Assumptions

- "Muted" means the project's own mute flag. Solo is a listening aid and does not decide what is exported.
- MIDI files carry no mute flag, so the option has an effect only for project files.
- The format number of `stems.json` stays 3: no field is added or renamed. Readers tell the two cases apart by the recorded
  option and the song track count.
