# Feature Specification: Anchor notes in an MGL track section

**Feature Branch**: `feat/g-mgl-anchors`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3812: an MGL track section can state fixed anchor notes for melody generation. MG-1537 built melody generation that keeps
fixed anchor notes and offers it through the MCP tool `melody.constrained`; its spec leaves MGL out. AC-1: "An MGL track section that states
anchor notes compiles to a melody that keeps every anchor at its time and pitch, and a song without anchors keeps its hash. An anchor outside
the section or the track's range is refused with its line number." Test `backlog.cap_0180.mgl_anchor_notes_kept` [fail: an anchor is moved,
dropped or ignored, a bad anchor is accepted, or a song without anchors changes].

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Are the bars of an anchor counted in the song or in the section? → A: In the section, bar 1 is its first bar, so that a section can be moved without rewriting its anchors.
- Q: What plays between the anchors when the track also has an engine or theme? → A: The anchored melody of MG-1537. It replaces the engine or theme in that section only; a second source of notes in the same section block is refused.
- Q: Do DENSITY and VARIATION of the track, TENSION and CADENCE change an anchored section? → A: No. It is treated like a written theme: only the loudness statements (ENERGY, VELOCITY, bar levels, a closing fade) act on it. A closing hit would cut notes, so it is refused together with anchors in that section.
- Q: Which leap limit holds? → A: The track's MAX_LEAP, otherwise 7 semitones, as in MG-1537.
- Q: Is an earlier plan that uses the new word as a name still valid? → A: Yes; the word is no reserved word.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Keep my notes, fill the rest (Priority: P1)

A musician, or an AI that writes a plan, knows a few notes of a melody: how it opens, where it peaks, how it closes. They write these notes
into one section of a track. The program writes the melody around them.

**Why this priority**: it is the first half of the acceptance, and without it the other story has no use.

**Independent Test**: compile a plan with three anchors in one section, one of them between beats, and read the notes of the song.

**Acceptance Scenarios**:

1. **Given** a section with anchors, **When** the plan is compiled, **Then** each anchor is one note of that track, with the stated start,
   length and pitch, and no other note of that melody sounds at the same time.
2. **Given** the same plan, **When** the melody is read, **Then** it fills the section from its first beat to its end, every pitch is in the
   track's range, and no step between neighbouring notes is larger than the leap limit.
3. **Given** a section with TENSION, ENERGY, VELOCITY and CADENCE goals, and a track with DENSITY and VARIATION, **When** the plan is
   compiled, **Then** every anchor still has its start, length and pitch.
4. **Given** the same plan and seed, **When** it is compiled twice, **Then** the songs are the same.
5. **Given** a track with an engine and anchors in one section, **When** the plan is compiled, **Then** the engine plays the other sections
   with the same notes as without the anchors.
6. **Given** a plan without anchors, **When** it is compiled, **Then** the song has the same hash as before this feature.

### User Story 2 - A wrong anchor is refused where it stands (Priority: P1)

An anchor that cannot be kept is refused. The message names the line of the anchor, so the writer can repair it.

**Why this priority**: it is the second half of the acceptance. A silently moved or ignored anchor is worse than none.

**Independent Test**: validate one plan per kind of mistake, each with the bad anchor on a known line.

**Acceptance Scenarios**:

1. **Given** an anchor that starts or ends outside its section, **When** the plan is validated or compiled, **Then** it is refused with the
   line of that anchor and nothing is generated.
2. **Given** an anchor above or below the track's range, **Then** it is refused in the same way, and the message names the range.
3. **Given** two anchors that overlap, or a velocity outside 1 to 127, **Then** it is refused in the same way.
4. **Given** anchors that no line can join within the leap limit, **When** the plan is compiled, **Then** it is refused with the line of the
   first anchor of the section and the limit.
5. **Given** a section with anchors and also an engine, theme, parameter, density, variation or MUTE of its own, or anchors on a drum or
   percussion track, or in a section that ends with a hit, **Then** the plan is refused as contradictory.

### Edge Cases

- Anchors that cover the whole section: the melody is exactly the anchors.
- An anchor between beats or shorter than a beat: kept exactly; the rest of the beat is filled.
- An anchor longer than a bar, or over a change of metre: kept exactly.
- An anchor whose start or length is no whole number of ticks: refused with its line.
- A plan in the JSON form has no lines: the refusal names the place in the document.
- A second section with the same name is refused as before, so the anchors of a block belong to one place in the song.
- A locked track or locked notes of an earlier song win, as for every other material; a PATCH for these bars is applied afterwards, as for
  every other material.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A track MUST be able to state 1 to 64 anchor notes for one of its sections, each with a pitch, a start (bar and beat, bar 1
  being the first bar of the section), a length, and an optional velocity (96 if left out).
- **FR-002**: Every anchor MUST be a note of the compiled song with the stated start, length and pitch. No later step of the compiler may
  move, shorten or drop it. Its loudness follows the section's dynamics like that of every other note.
- **FR-003**: The other notes of the section MUST follow the rules of the anchored melody of MG-1537: inside the track's range, in the key,
  chord notes on strong beats where a line allows it, neighbours no further apart than the leap limit. The limit is the track's MAX_LEAP if
  it is given, otherwise 7 semitones.
- **FR-004**: In that section the anchored melody MUST replace the track's own engine or theme. The other sections MUST keep their notes.
- **FR-005**: An anchor outside its section or outside the track's range MUST be refused with an error that carries the anchor's line and
  column (text form) and its place in the document (both forms). The track's range is its REGISTER if given, otherwise the range of its
  instrument.
- **FR-006**: Overlapping anchors, more than 64 anchors, a velocity outside 1 to 127, inexact times, anchors no line can join, and the
  contradictions of story 2 MUST be refused in the same way. Nothing is generated.
- **FR-007**: A plan without anchors MUST compile to the same song, byte for byte, as before.
- **FR-008**: Text and JSON form MUST carry the same anchors; formatting a plan and reading it again MUST give the same plan.
- **FR-009**: The change MUST be additive: every earlier plan stays valid, including one that uses the new word as a name. Grammar and schema
  get the next revision numbers, and the registered earlier revisions keep their recorded files.

### Key Entities

- **Anchor**: pitch, start in the section, length, velocity; belongs to one section of one track.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the anchors of the test plans are found in the song at their time, length and pitch.
- **SC-002**: 100% of the planted bad anchors are refused with the right line.
- **SC-003**: 0 plans of the version corpus change their song.
- **SC-004**: the test fails when an anchor is moved, dropped or ignored, when a bad anchor is accepted, and when a song without anchors
  changes; each of these is shown once.

## Assumptions

- Out of scope: anchors for a whole track without naming a section, anchors in the studio windows, and teaching the AI texts to use anchors
  (a change to a prompt needs its own id).
- The rules of the anchored melody (MG-1537) are taken over unchanged.

## Dependencies

- MG-1537 (anchored melody). Grammar 7 and schema 9 of MG-1424 are the base of the new revision (lead, 2026-12-21).
