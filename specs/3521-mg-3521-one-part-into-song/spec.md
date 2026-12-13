# Feature Specification: Add one part to a song

**Feature Branch**: `feat/b1000-album-app`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-3521: a person has a song and wants one more part, for example a pad. The app writes one new part that follows the chords, sections and tempo of the song. Every other part stays the same, and
the new one is a proposal until the person accepts it.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Where can it be used? → A: From the command line and scripts (`studio part add`), and from everything that uses the same function. A button in the window is a feature of its own.
- Q: What does the person choose? → A: The role; if wanted the name, the engine, the sections and the seed. Without a choice: name of the role, the first engine the app uses for that role, all
  sections, seed 1.
- Q: How does it follow the song? → A: It is written section by section with the song's key, chords, metres and tempo. Its loudness follows the energy of each section.
- Q: What about locked sections and bars? → A: No note is written there; the answer says how many were left out. If nothing is left, the request is refused.
- Q: Which sound and channel? → A: The sound that a part of this role has in the song already, else the usual instrument of the role, in the song's tuning; on a free channel, or if none is free, on a shared
  one, as elsewhere. In a song that leaves its sounds to the DAW (MG-3552) the new part does so too.
- Q: How is it a proposal? → A: It is stored as a candidate beside the song and listed under `studio proposals`. Accepting it is the existing command.
- Q: Does it use an AI model? → A: No, only the built-in engines; nothing leaves the machine.

### Session 2026-12-13

Found with `/speckit-clarify`; answered with documented, reversible defaults (no owner question needed).

- Q: The song has a pad already, and a second one is asked for? → A: It gets a name with a number ("pad 2") and the sound of the first one.
- Q: What if the chosen engine can't write a section? → A: The app uses its usual replacement engine for that section, as elsewhere, and the answer says so.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One more part, nothing else touched (Priority: P1)

The musician likes a song with five parts and wants a pad under it.

**Why this priority**: today a person has to make the whole song again to get a pad.

**Independent Test**: add a pad to a song with five parts and compare all five.

**Acceptance Scenarios**:

1. **Given** a song, **When** a pad is added, **Then** the proposal has one part more, and the notes, controls and settings of every other part are identical (hash).
2. **Given** the same song, engine and seed, **When** it is done again, **Then** the same notes are written.

### User Story 2 - The part belongs to the song (Priority: P1)

The musician listens to the proposal together with the song before accepting it.

**Why this priority**: a part that ignores the chords is of no use.

**Independent Test**: a song whose chords change; a pad written for it.

**Acceptance Scenarios**:

1. **Given** a song with chords, **When** a pad is added with the chord engine, **Then** at each chord its notes are notes of that chord, and the notes lie within the chosen sections.
2. **Given** the proposal, **When** it has not been accepted, **Then** the song is unchanged; **When** it is accepted, **Then** the song has the new part.
3. **Given** a song with one locked section, **When** a pad is added, **Then** it has no note in that section, and the answer says how many notes were left out.

### Edge Cases

- A name that another part has, an unknown role, engine or section: refused with the valid choices.
- An engine that fails for a section: the usual replacement, named in the answer. No note at all: refused.
- A drum part: on the drum channel, with the drum engines.
- A key change inside the song: each section is written in the key that counts at its start.
- A song without sections: written over all bars. A song without chords: the engine uses the key.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The app MUST write one new part for a role into a copy of the song, limited to the chosen sections.
- **FR-002**: Every other part, the chords, sections, tempo, metres and locks MUST stay identical; this is checked before the result is handed over.
- **FR-003**: The result MUST be stored as a proposal on a given version of the song and MUST NOT change the song.
- **FR-004**: Locked sections and bars MUST stay free of new notes; the number left out is reported.
- **FR-005**: The answer MUST name the part, engine, sections, number of notes, seed and the proposal.
- **FR-006**: Same song, choices and seed MUST give the same notes. No network.

## Success Criteria *(mandatory)*

- **SC-001**: 0 differences in all other parts for six roles.
- **SC-002**: For a chord part written by the usual chord engine, 100 percent of the notes are notes of the chord that sounds at their start.
- **SC-003**: After a proposal the hash of the song is unchanged.

## Assumptions

- Evidence: `core.part_proposals`; written and compiled, not run. The run is deferred to the final test run.
- The overview of commands (parity map, generated catalogs) is kept by the lead.
