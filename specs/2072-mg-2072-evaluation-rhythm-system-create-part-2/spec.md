# Feature Specification: A drum part with its own feel for each drum

**Feature Branch**: `feat/b1000-ai-music-1` (ledger id MG-2072, acceptance criterion AC-4)

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-2072 AC-4: separate timing and velocity offsets per drum role and bar position, drawn from the seed,
off by default. The values are set by hand and labelled 'convention, not measured'."

## Background

The program writes every drum hit exactly on the grid. A drummer does not play like that: the snare lies a little behind the beat,
the hi-hat moves more than the bass drum, and the first beat of a bar is the steadiest. The program can already bend a whole line
with one groove, but that moves every drum alike. This feature gives each drum its own small shift and its own loudness, and these
depend on where in the bar the hit is.

## Clarifications

### Session 2026-12-12

Autonomous defaults (reversible decisions, nobody was asked).

- Q: Are the values measured from drummers? → A: No. They are set by hand from common teaching ("convention, not measured"), and
  the program says so wherever it names them. The Groove MIDI data is not used: its licence needs a decision of the owner.
- Q: Does a hit get a new shift in every bar? → A: No. The same drum at the same place in the bar gets the same shift in every bar.
  So the part has a steady feel and no random jitter.
- Q: How large is the largest shift? → A: One fifth of a sixteenth note, at 100 percent. Nobody hears another rhythm, and no
  hit changes places with its neighbour on the grid.
- Q: How is it set? → A: As a whole percentage from 0 to 100. 0 is off, and it is the default.
- Q: Does it change pitch or number of hits? → A: Never. A hit may become shorter when it would touch the next hit of the same
  drum.
- Q: What about locked notes? → A: They stay exactly as they are.
- Q: Which tracks? → A: Tracks with the role drums or percussion. On a track that is not on the drum channel the number of a note
  is a pitch, so all its hits count as one kind, "other".
- Q: What about MGL? → A: No new word in the language. It is a setting of the compile, like the one for following the chords, and
  it is stored with the song so that a replay gives the same notes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Give the drums of a song some feel (Priority: P1)

A person compiles a plan with a feel of 60 percent. The drums move a little; everything else stays.

**Independent Test**: compile one plan with and without the setting and compare the tracks.

**Acceptance Scenarios**:

1. **Given** a plan with drums and bass, **When** it is compiled with a drum feel of 60, **Then** the drum notes have other starts
   or velocities, and the bass notes are the same.
2. **Given** the same plan and seed, **When** it is compiled twice with the same feel, **Then** both songs are equal; with another
   seed the drums differ.
3. **Given** no setting or the value 0, **When** it is compiled, **Then** the file has the same bytes as before this feature.
4. **Given** a song compiled with a feel and stored, **When** it is reproduced, **Then** the notes are the same.

### User Story 2 - Each drum has its own offsets (Priority: P1)

**Acceptance Scenarios**:

1. **Given** hits of the bass drum, snare and hi-hat on the same beat, **When** the feel is applied, **Then** they get different
   shifts.
2. **Given** snare hits on beat 2 and beat 4, **When** the feel is applied, **Then** the two places have their own shift, and each
   has the same shift in every bar.
3. **Given** a part, **When** a ride is added to it, **Then** the shifts of the other drums do not change.

### User Story 3 - The AI can ask for it (Priority: P2)

**Acceptance Scenarios**:

1. **Given** the tool `rhythm.drums`, **When** it is called with `feel_percent` 50, **Then** the answer has the moved notes, and its
   provenance names the percentage and the label of the values.
2. **Given** a call without it, **When** it runs, **Then** the answer is as before.

### Edge Cases

- A hit on the first tick of the song or of a bar is never moved before it.
- A hit at the end of a bar stays in its bar.
- A value outside 0 to 100 is refused before anything is written.
- A changing metre: the places in the bar are counted in the metre of that bar.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each drum role (bass drum, snare, hi-hat, cymbal, tom, other) MUST have its own timing and velocity values, and each
  kind of bar position (first beat, another beat, half beat, in between) its own share of them.
- **FR-002**: The offset of a hit MUST follow only from the seed, the drum role and the place in the bar.
- **FR-003**: A shift MUST NOT be larger than one fifth of a sixteenth note at 100 percent, and smaller in proportion below.
- **FR-004**: Every hit MUST stay in its bar and keep its pitch. The number of hits MUST stay. A velocity stays within 1 to 127.
- **FR-005**: Locked notes MUST NOT change, and no moved hit may overlap a locked hit of the same drum.
- **FR-006**: The setting MUST be off by default, and the default output MUST stay the same byte for byte.
- **FR-007**: It MUST be reachable with `midigenesis mgl compile --drum-feel PERCENT` and as `feel_percent` of the AI tool
  `rhythm.drums`.
- **FR-008**: A song compiled with it MUST store the percentage, and `studio reproduce` MUST use it.
- **FR-009**: The values MUST be labelled "convention, not measured" in the help and in the tool. No claim is made that the result
  sounds better or like a person.

### Key Entities

- **Drum feel table**: one row per drum role and per bar position. See [contracts/drum-feel.md](contracts/drum-feel.md).

## Success Criteria *(mandatory)*

- **SC-001**: In the planted part, the bass drum, snare and hi-hat on one beat have three different shifts at 100 percent for more
  than half of the 20 seeds of the test (two of them can fall on the same tick by chance), and no shift is larger than one fifth of a sixteenth.
- **SC-002**: A planted version with one shift for all drums is rejected by the test's check.
- **SC-003**: Without the setting, two compiles have the same bytes, and the stored song does not name the setting.

## Assumptions

- Evidence: CTests `engines.drum_feel` and `cli.mgl_drum_feel_flag` (new). Written, not run; the run is deferred to the final test
  run. `rhythm.drums` is checked in `test_mcp_rhythm` (extended).
- Only AC-4 of MG-2072 is done here.
