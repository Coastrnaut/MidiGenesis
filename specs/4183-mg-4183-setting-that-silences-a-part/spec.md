# Feature Specification: A setting that leaves a part without notes is named

**Feature Branch**: `fix/sheet-faults`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-4183: A setting that leaves a part without notes is named. DENSITY 0 takes a part from 56 notes to none and mgl compile exits 0 without a word (compiler.cpp:783). AC-1: mgl compile and mgl validate name each part that ends up without notes because of its setting, with the line [planted: silent] | AC-2: the value stays allowed, and exit code and notes stay as today | AC-3: a part meant to rest in a section is not named | AC-4: the studio and the MCP tool show the same text."

## Confirmed fault (read on fb5dd0b012 + ddf6e82066)

A cell's `DENSITY 0` keeps none of the engine's notes (the thinning keeps a note only for a density above 0), and the
strong-beat note of the compiler is given only for a density above 0, so `midigenesis mgl compile` writes the part empty
and exits 0 without a word. The `ARRANGE ENERGY` thinning (share 0.4 + 1.2 e of the onsets below e 0.5) can also take the
last onsets of a short cell. `mgl validate` says nothing either.

## Clarifications

### Session 2026-12-22

- Q: What exact text does the note carry? → A: "track T in section S: DENSITY 0 leaves it without notes" on every surface;
  the compile-only cases add the count: "track T in section S: DENSITY d leaves it without notes (the engine wrote N)"; for ENERGY "ARRANGE ENERGY e leaves it
  without notes"; hint "raise DENSITY, or MUTE the track in this section if it is meant to rest". The path is the track's, the
  line the track's line. For ARRANGE ENERGY the hint reads "give the section ENERGY 0.5 or more, or MUTE the track in this
  section if it is meant to rest" (research, 2026-12-25).
- Q: What if a PATCH adds notes to the track in that section? → A: the part is not named, since it is not silent (research,
  2026-12-25).
- Q: Should the note be a warning or a note? → A: a note (severity "note"), like `mgl.compile.density_strong_beats`, so no
  exit code and no `--strict` style refusal changes (AC-2).
- Q: When validate and compile both see a DENSITY 0 cell, is it named twice in a compile? → A: once: compile's own check names
  only cells the static check did not (DENSITY above 0, or ENERGY).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The part that a setting silences is named (Priority: P1)

A person (or the AI) writes `DENSITY 0` for a track, or for a track in one section, and compiles or checks the plan. The
output names the track, the section, the setting and the line, so the person knows why the part is silent.

**Why this priority**: the fault: a whole part disappears without a word.

**Independent Test**: compile and validate a plan with `TRACK BASS { ENGINE bass_octave; ...; DENSITY 0 }` and with `IN CHORUS
{ DENSITY 0 }`; each output has one note per silenced part in a section, with the line of the track.

**Acceptance Scenarios**:

1. **Given** a plan whose track BASS has DENSITY 0 and plays in two sections, **When** the person runs `mgl compile` and
   `mgl validate`, **Then** both name "track BASS in section VERSE" and "... CHORUS", the setting DENSITY 0 and the track's line.
2. **Given** the same plan with DENSITY 0 only `IN CHORUS`, **When** compiled, **Then** only CHORUS is named.
3. **Given** a plan where ARRANGE ENERGY thinning takes every onset of a cell, **When** compiled, **Then** that cell is named
   with ENERGY as the setting (compile only; validate does not run the engines).
4. **Given** the planted check that names nothing, **When** the test runs, **Then** it fails.

### User Story 2 - Nothing else changes (Priority: P1)

**Why this priority**: the value is allowed and existing songs must not change.

**Independent Test**: the compiled MIDI bytes and the exit code of the plans above, and of plans without a silenced part, are
the same before and after.

**Acceptance Scenarios**:

1. **Given** any plan, **When** compiled, **Then** its notes and MIDI bytes and the exit code are as today; the only change is
   the new note in the diagnostics.
2. **Given** a plan without a silenced part, **When** compiled or validated, **Then** its diagnostics are as today.

### User Story 3 - A part meant to rest is not named (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a track with `IN VERSE { MUTE }`, a track not listed for a section (`SECTIONS`), a cell rested by the ARRANGE
   ENERGY entry rule, a THEME, PHRASE or anchor cell (no engine), or an engine that writes no note in a section, **When** compiled and validated, **Then** none is named.

### User Story 4 - The same text everywhere (Priority: P2)

**Acceptance Scenarios**:

1. **Given** the plan of US1, **When** checked through `mgl validate`, the MCP tool `mgl_validate` and the studio's check,
   **Then** each shows the same code and text (they share one check).

### Edge Cases

- A DENSITY so small that the thinning keeps no note of a short engine output (for example 0.05 of 10 notes): named at
  compile (the engine ran); not at validate, which runs no engine.
- A THEME, PHRASE or anchor cell: DENSITY thins engine notes only, so such a cell is never named for DENSITY.
- DENSITY 0 on an engine that would write nothing in the section: named, on both surfaces, without a count (FR-002, FR-004).
- DENSITY 0.01 on a bass that writes 32 notes in a 4-bar section: named at compile with the count, not at validate; the MIDI file
  keeps the bytes of the build without this change.
- Drums and percussion are named like any other role.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mgl compile` MUST add one note `mgl.compile.setting_silences` for each track in a section (a cell) where the engine
  wrote notes (counted after they are cut to the section, before DENSITY and ENERGY thin them) and the cell's DENSITY or the ARRANGE ENERGY thinning left none, naming track, section, setting with its value,
  and the track's line.
- **FR-002**: `mgl validate` (and every caller of the same check) MUST add the same note, with the same text, for each engine
  cell whose DENSITY is 0, the one case known without running an engine. Compile reports such a cell once.
- **FR-003**: The note's severity is "note": no exit code, no note of the song, no MIDI byte and no metric value changes.
- **FR-004**: A cell that is muted, not played in the section, rested by the ENERGY entry rule or not driven by an engine MUST NOT
  be named, nor one where a PATCH adds a NOTE to the track in that section. Under a DENSITY above 0 or the ARRANGE ENERGY thinning, a cell whose engine wrote no note MUST NOT be named either. A
  DENSITY 0 cell is named by FR-002 whatever its engine writes, since that setting alone leaves it without notes, and compile and
  validate name it alike.
- **FR-005**: The MCP tool and the studio show the note through the existing shared check, unchanged in shape.

### Key Entities

- **Silenced cell**: a played engine cell whose DENSITY is 0, or a track in a section whose engine wrote notes and whose DENSITY
  above 0 or ARRANGE ENERGY thinning removed them all.

## Success Criteria *(mandatory)*

- **SC-001**: For the test plans, 100% of the silenced cells are named in compile and validate (DENSITY) or compile (ENERGY), and
  the planted check that names nothing fails.
- **SC-002**: 0 changed MIDI bytes and exit codes for the test plans (against the sha that the build without this change
  writes) and for the shipped example plans.
- **SC-003**: 0 named cells among the rest cases of US3.
- **SC-004**: validate and the MCP check give identical text for the US1 plan.

## Assumptions

- "Part" is read per section (a cell), since a part silent in one section is the reported problem.
- The text stays out of the song sheet and the AI's prompt (the lead's limit for this batch).
- No grammar change: DENSITY 0 stays allowed.
