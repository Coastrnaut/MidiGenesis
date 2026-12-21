# Feature Specification: Role-to-instrument routing dictionary at MIDI export (MG-2205)

**Feature Branch**: `feat/g-sound-routing` (group branch; spec folder `specs/2205-mg-2205-rs-002-residual-no-role-to-instrument-routing-dictionary-in`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-2205 (source CAP-0564, nearest MG-1156, MG-1158). AC-1: Export writes a routing dictionary that maps each
track role to a named DAW instrument and its MIDI channel and program, which the musician can edit, and the export uses it
for every track. Test `backlog.cap_0564.ac01_role_to_instrument_routing_dictionary` [fail: only MusicXML part names are
written, with no role-to-instrument map].

## Background

Today the MIDI export (MG-3591) gives every lane a channel through the channel plan and keeps each track's own program.
A musician who loads the files into a DAW template has no file that says which role goes to which instrument, and no way
to change channels and programs for a whole song at once.

## Clarifications

### Session 2026-12-21

Autonomous run; reversible lead defaults.

- Q: Where is the dictionary written and edited? → A: A separate plain JSON file the musician names on the command line
  export (`--routing FILE`). If the file does not exist, the export writes it from the song and uses it; if it exists, the
  export reads it (the musician's edits) and uses it. It is never written into the song.
- Q: What does "uses it" change in the MIDI file? → A: Every track of a role gets the dictionary's channel and program.
  The instrument name is the DAW-facing label and is kept in the dictionary and the export report; track names stay.
- Q: What if the channel plan has to move a lane off its dictionary channel (two roles on one channel that cannot share)?
  → A: The export is refused with the lanes named and nothing is written; it never silently changes the musician's map.
- Q: Is an existing routing file ever rewritten by the export? → A: No. An existing file is only read; the export writes it
  only when it does not exist, so the musician's edits are never lost.
- Q: Studio window? → A: Out of scope for this id; the command line export and the core function are the surface.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Get a routing map and export through it (Priority: P1)

A musician exports a song with a routing file name. The first time, the file is made: one entry per role in the song, each
with an instrument name, channel and program taken from the song. They change an entry (for example the bass to channel 5,
program 34, "Finger Bass") and export again; every bass track in the MIDI file now plays on channel 5 with program 34, and
the report says which tracks changed.

**Why this priority**: It is the acceptance.

**Independent Test**: `backlog.cap_0564.ac01_role_to_instrument_routing_dictionary`.

**Acceptance Scenarios**:

1. **Given** a song and a routing file name that does not exist, **When** the song is exported, **Then** the file lists every
   role in the song once with an instrument name, a channel 1..16 and a program 1..128, and the MIDI file equals an export
   without the file.
2. **Given** that file edited for one role, **When** the song is exported again, **Then** every track of that role has the
   edited channel and program in the MIDI file, every other track is unchanged, and the report names the changed tracks.
3. **Given** no routing file name, **When** the song is exported, **Then** the MIDI bytes are identical to today's.

### Edge Cases

- The file lacks a role that the song has: refused, the role named, nothing written.
- The file has a role the song does not have: kept and ignored (one template serves many songs).
- A channel outside 1..16, a program outside 1..128, an unknown role, a duplicate role, a wrong schema, or a file over
  256 KiB: refused with the entry named; nothing written.
- Drums: the generated entry takes the drum track's channel (channel 10 in generated songs); the musician may change it.
- More than one port (`--ports`): the dictionary's channel applies on whichever port the plan puts the lane; only a
  changed channel counts as a move.
- Two roles on one channel with different programs: refused (see Clarifications).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The export MUST write a routing dictionary when asked for a file that does not exist, with one entry per role
  of the song: role, instrument name, channel (1..16), program (1..128).
- **FR-002**: The export MUST read an existing routing dictionary and apply its channel and program to every track of each
  role.
- **FR-003**: Without a routing dictionary the export MUST be byte-identical to the export before this feature.
- **FR-004**: An invalid dictionary, a missing role, or a plan that would move a lane off its dictionary channel MUST refuse
  the export with the reason, and nothing MUST be written.
- **FR-005**: The report MUST name the dictionary used and every track whose channel or program it changed.
- **FR-006**: The song itself MUST NOT be changed by the export.

### Key Entities

- **Routing dictionary**: schema name and version, and a list of entries (role, instrument name, channel, program).

## Success Criteria *(mandatory)*

- **SC-001**: 100% of the tracks of an edited role carry the edited channel and program in the exported file.
- **SC-002**: Exports without a routing file are byte-identical to the previous release on the test songs.
- **SC-003**: Every refusal leaves the output folder unchanged.

## Assumptions

- Channel and program are written as 1-based numbers in the file (as DAWs show them).
- The generated instrument name is the General MIDI program name of the first track of that role ("Drum kit" for drums).
- Depends on MG-3582 and MG-3591 (channel plan and planned export), both done.
