# Feature Specification: MG-3482 one part as a named clip with an audition file (part 1 of 2)

**Feature Branch**: `feat/r7-g091-export`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "Export one generated part as a named clip with an audition file. AC-1: one part exports as a
MIDI clip whose name holds the song, part and section; its notes equal the part in the song. AC-2: an audition sound file
with a chosen lead-in and tail is written beside it; its length equals lead-in, part and tail. AC-3: the clip's record names
the generator request and the later edits; a part changed too much says unclear. AC-4: the time to the first playable result
is measured while an edit is saved."

## Clarifications

### Session 2026-12-22

- Q: Which sample rate and channels does the sound file use? → A: the synthesizer's defaults (44100 Hz, stereo, 16-bit), or the rate given in the render options.
- Q: When two sections have the same label, which one is used? → A: the first in song order; the request may give a start bar instead.
- Q: Which clip name is used when the song has no title? → A: "untitled".
- Q: Is the part matched by name or id? → A: by track name first, else by stable id written as a number; an unmatched or ambiguous name (two parts with that name) is refused.

### Session 2026-12-24

- Q: Where does a person reach the export? → A: the command `midigenesis part-clip` (contracts/part-clip.md, converge T008); the studio action stays with the split.

## Scope and split

The item is size L. This feature builds AC-1 and AC-2 as one offline export of one part in one section. Proposed split
(not built here): AC-3, the clip's record of the generator request and later edits ("unclear" when the part changed too
much), needs the part history of the workspace; AC-4, the time to the first playable result while an edit is saved, needs
the studio's save path. MG-1040 section clips and MG-1427 loop auditions are unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One part as a named MIDI clip (Priority: P1)

A producer wants the bass of the chorus alone, to drop into a DAW. They pick the part and the section and get one MIDI
clip named after the song, the part and the section, holding exactly that part's notes of that section, starting at the
clip's beginning.

**Why this priority**: AC-1; the clip is the thing a producer takes away.

**Independent Test**: Export the bass of the chorus of a planted two-part song; read the clip back.

**Acceptance Scenarios**:

1. **Given** a song "Night Drive" with parts bass and keys and sections verse (bars 1-2) and chorus (bars 3-4), **When**
   the bass of the chorus is exported, **Then** the clip is named "Night Drive - bass - chorus" and holds exactly the bass
   notes that start in bars 3-4, each moved earlier by the chorus start, with pitch, velocity and length unchanged.
2. **Given** the same request, **When** the clip is read back, **Then** it has no keys notes and no notes of the verse.
3. **Given** a part or a section that the song does not have, **When** asked, **Then** the export is refused with a
   message naming what is missing and nothing is written.

### User Story 2 - An audition file beside the clip (Priority: P1)

The producer wants to hear the clip before dragging it in. Beside the clip a sound file is written: a chosen stretch of
silence, the part as it sounds in the song for the section's length, then a chosen tail for the last notes to ring out.

**Why this priority**: AC-2.

**Independent Test**: Export with a lead-in of 0.5 s and a tail of 1.5 s; measure the sound file.

**Acceptance Scenarios**:

1. **Given** a chorus lasting exactly 4 s at the song's tempo, a lead-in of 0.5 s and a tail of 1.5 s, **When** exported,
   **Then** the sound file lasts exactly 6 s (to the sample at the chosen rate) and the lead-in is silent.
2. **Given** a part that plays in the section, **When** exported, **Then** the sound after the lead-in is not silent;
   **Given** a part with no notes in that section, **Then** the whole file is silent and the clip has no notes.
3. **Given** a negative lead-in or tail, **When** asked, **Then** the export is refused.

### Edge Cases

- A note that starts in the section and lasts past its end keeps its full length in the clip; the audition cuts at the
  tail's end.
- Notes of the part that start before the section are not in the clip, even when they still sound.
- Names with characters a file name cannot hold are made file-safe by the shared export name rule; the clip's name inside
  the file keeps the readable text.
- Muted parts can still be exported on purpose: the export plays the chosen part only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The export MUST take a song, one part (by name or id), one section (by label), a lead-in and a tail in
  seconds (default 1.0 and 1.0), and write "<song> - <part> - <section>.mid" and ".wav" into a chosen folder.
- **FR-002**: The clip MUST hold exactly the part's notes that start inside the section, moved by the section's start, and
  carry its name as the sequence name; tempo and metre are the song's at the section start.
- **FR-003**: The sound file MUST be made by the existing original offline synthesizer, with only the chosen part playing,
  and MUST last lead-in + section length (song time) + tail, rounded to whole samples; the lead-in MUST be silent.
- **FR-004**: An unknown or ambiguous part, an unknown section, or a negative lead-in or tail, MUST be refused with nothing written.
- **FR-005**: The song is only read; existing exports and their bytes are unchanged; no provider, no network; the core
  stays Qt-free; tests write only into their temporary folder and no audio is committed.

### Key Entities

- **Part clip**: name, clip notes, sound buffer, the section's start and length, the file paths written.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted song the clip's notes equal the part's notes of the section (same count, each the same after
  the shift) and no other note is present.
- **SC-002**: The sound file's length equals lead-in + section + tail to the sample, for two different lead-in and tail
  choices; its lead-in samples are all zero.
- **SC-003**: The split items (AC-3, AC-4) are named in the report with a proposed id each.

## Assumptions

- The default lead-in and tail of one second each are reversible defaults (lead decision).
- A CLI or studio action is not part of this feature; it can come with the split.

## Notes: proposed split (part 2 of 2, new ids for the lead to allocate)

- **Clip record of origin** (ledger AC-3): the clip's record names the generator request that made the part and the
  later edits, read from the workspace's part history; when the part changed too much to tell, it says "unclear".
- **Time to first playable result** (ledger AC-4): measured in the studio while an edit is being saved, with a named
  budget and a test that saves during the export.
- **Surfaces**: a CLI flag and a studio action for this export, with the interface index regenerated.
