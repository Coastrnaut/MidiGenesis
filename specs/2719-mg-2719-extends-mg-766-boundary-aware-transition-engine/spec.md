# Feature Specification: MG-2719 regenerated spans know their place in the form

**Feature**: `2719-mg-2719-extends-mg-766-boundary-aware-transition-engine` · **Created**: 2026-12-22 · **Status**: Draft
**Input**: ledger AC-1..AC-3 of MG-2719 (rule-8 residual of the passed MG-766, source R8-446).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A regenerated span is given its place in the song's form (Priority: P1)

As a person regenerating a few bars, I want the generator to know which section those bars belong to (its position in
the form and its declared tension), as the MGL compiler already tells it, so the new bars fit the song's structure
(backlog.r8_446.ac01).

**Independent Test**: regenerate a span inside a section with the opt-in form-aware flag; the engine receives the
section's position and declared tension; without the flag the result is byte-identical to today.

**Acceptance Scenarios**:

1. **Given** a song with named sections (intro, verse, chorus), **When** bars of the verse are regenerated with the
   form-aware flag, **Then** the report names the section ("verse", index 1 of 3) and its declared tension, and the
   engine received that position.
2. **Given** the same song and seed, **When** the bars are regenerated without the flag, **Then** the result equals the
   regeneration before this feature, event for event.
3. **Given** a section whose declared tension differs from neutral, **When** an engine that reads the tension cue
   regenerates bars there with the flag, **Then** its output differs from the run without the flag and is the same for
   the same seed.

### User Story 2 - A span that ends on a named section boundary leads into the next section (Priority: P1)

As a person regenerating the bars before a chorus, I want the last bar to lead into the chorus (a drum fill ramp, a
pickup in pitched parts), aligned with the named boundary, while a span ending inside a section is left alone
(backlog.r8_446.ac02).

**Independent Test**: regenerate the last bars of the verse with the flag; the bar before the chorus is shaped and the
report says "verse -> chorus, shaped"; notes before that bar equal the unshaped run; a span ending one bar earlier is not
shaped.

**Acceptance Scenarios**:

1. **Given** a span ending exactly where the chorus starts, **When** the drums are regenerated with the flag, **Then**
   the velocities of the fill bar never fall from note to note, no note is added or removed, and the notes before the
   fill bar equal the unshaped run.
2. **Given** the same span, **When** a pitched part is regenerated with the flag, **Then** its last note moves to a pitch
   next to the chorus's arrival root and is held to the boundary.
3. **Given** a span ending inside the verse, **When** it is regenerated with the flag, **Then** nothing is shaped and the
   report says "not on a section boundary".
4. **Given** a span ending at the last section's end, **When** it is regenerated with the flag, **Then** nothing is
   shaped (no following section).

### User Story 3 - The step reads no held-out measure (Priority: P2)

As a researcher, I want proof that the new regeneration step never calls the held-out seam measures or the cadence
classifier (backlog.r8_446.ac03).

**Independent Test**: the held-out guard scans the regeneration source as it scans the transition engine; a planted
call to a held-out function is caught.

**Acceptance Scenarios**:

1. **Given** the regeneration source with the form-aware step, **When** the held-out guard runs, **Then** it finds no
   held-out name there.
2. **Given** a planted copy of the source naming a held-out function, **When** the guard runs on it, **Then** it fails.

### Edge Cases

- A song without sections: the flag gives an unknown position (index -1, count 0); nothing is shaped; the report says
  "no sections".
- A span that starts in one section and ends in another: the cue is the section holding the span start; the boundary
  check uses the span end.
- A locked note in the shaped bar: never moved (regeneration lock rules apply first).
- Neutral declared tension (0.5): the tension cue changes nothing, as in MGL compilation.

## Clarifications

### Session 2026-12-22

- Q: Which notes does the boundary step shape, the fresh notes only or every note of the bar? → A: only the fresh notes
  of the regenerated span, after the lock and protection rules chose them; kept, locked and protected notes are never
  moved (FR-003).
- Q: How is "the section holding the span start" found when sections overlap or leave gaps? → A: the first section (in
  song order) whose bars contain the start bar; none found means an unknown position (index -1) and nothing is shaped.
- Q: Does a declared cadence stop the pitched pickup as in MGL? → A: regenerated spans carry no cadence cue, so the
  pickup always applies to pitched roles at a named boundary.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Regeneration takes an opt-in form-aware flag (default off; off gives byte-identical results to today).
- **FR-002**: With the flag, the engine of every regenerated track receives the position-in-form cue of the section
  holding the span start: section index, section count, declared tension (no cadence cues).
- **FR-003**: With the flag, when the span end equals a section's end and another section follows, the MG-766 boundary
  step shapes the bar before the end on each regenerated track (fill ramp for drum roles, pickup for pitched roles);
  otherwise nothing is shaped.
- **FR-004**: The report states the section the span is in, the section it leads into (or none), and whether and why the
  boundary was or was not shaped: "shaped", "not on a section boundary", "no following section", "no sections". A
  section's name is its label, else its type. Each track's log line ends with "; form: <section> -> <next|none> (<reason>)" (the report keeps one
  line for each track).
  With the flag off these fields are empty and the log is unchanged.
- **FR-005**: The step reads only the cue, the span, the declared chord and the key; it draws no random numbers and names
  no held-out measure; the held-out guard covers the regeneration source.
- **FR-006**: Results are the same for the same song, span, seed and flag.
- **FR-007**: Shaping changes only fresh notes chosen after the lock and protection rules; the existing post-check of
  the regeneration still runs, so a locked or protected note is never moved.

### Key Entities

- **Form position of a span**: section name, index, count, declared tension, and the next section's name.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: backlog.r8_446.ac01..ac03 pass in the agent's targeted run and the batch gate; core.r6_boundary_transitions,
  governance.r6_boundary_transition_heldout and the existing regeneration tests still pass.
- **SC-002**: 0 existing regeneration outputs or goldens change (flag off by default).
- **SC-003**: Planted faults caught: flag ignored (ac01), boundary step skipped (ac02), held-out call planted (ac03).

## Assumptions

- Regeneration means the selective regeneration of a bar range (the MG-1059 seam every caller uses).
- Callers (CLI, MCP, studio) keep their current behaviour; exposing the flag on them is later work.
- The cadence cues stay empty for regenerated spans (no declared cadence source for them).
