# Feature Specification: GENRE in MGL changes generation

**Feature Branch**: `feat/mg-3743-3763-genre-gen`
**Created**: 2026-12-19
**Status**: Draft
**Input**: ledger MG-3763 (Music suggestion MS-33, owner decision 306; predecessor MG-3743). Source: Music's writing test
drive of build f720663c14, finding S6: `mgl compile funk.mgl` printed `note mgl.compile.unrealized: GENRE funk is
recorded with the song and changes no note`, and the song played synth bass 38, piano 0 and square lead 81, while
`generate --preset funk` uses bass 33, clean guitar 27, brass 61 and funk engines.

## Background

Since MG-1396 an MGL plan may state `GENRE <preset id>`. It is checked against the preset ids (an unknown id is refused
with `mgl.sem.unknown_genre` and a "did you mean"), kept with the song and compared with a brief by `analyze`, but it
changes no note. Every MGL song in a genre therefore needs the same engine and instrument boilerplate by hand.

## Clarifications

### Session 2026-12-19 (autonomous defaults, recorded as reversible lead decisions)

- Q: Does a filled engine start only at the preset's activation energy, or play in every section? → A: every section the
  track plays, exactly as if the plan had an ENGINE line; the preset's activation energy is not applied (FR-001).
- Q: Where do the genre_default notes appear? → A: wherever compile diagnostics appear (`mgl compile`, preview, the
  MCP and workspace compile paths); `mgl validate` without a compile is unchanged (FR-003).
- Q: Does the filled engine get the preset's engine parameters? → A: no; the preset entries carry no parameters
  beyond the engine id, so the engine runs with its defaults and any PARAM the track states (FR-001).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - GENRE fills what a track leaves open (Priority: P1)

A songwriter writes `GENRE FUNK` and `TRACK BASS { ROLE BASS }`, `TRACK GTR { ROLE GUITAR }`. The song compiles with the
funk preset's engines and instruments for those roles, and the compile says what it filled.

**Why this priority**: S6; it removes boilerplate from every genre song and makes GENRE mean what it says.

**Independent Test**: compile a planted plan with GENRE FUNK and role-only tracks; read the MIDI programs and the notes.

**Acceptance Scenarios**:

1. **Given** a plan `GENRE FUNK` with `TRACK BASS { ROLE BASS }` and `TRACK GTR { ROLE GUITAR }`, **When** it is
   compiled, **Then** the bass track has program 33 (electric bass) and plays the funk bass engine, the guitar track has
   program 27 (clean guitar) and plays the funk guitar engine, and the compile lists one `mgl.compile.genre_default`
   note per filled field naming the track, the value and the genre (AC-1).
2. **Given** the same plan with `PROGRAM 38` on the bass track, **When** compiled, **Then** the bass keeps program 38
   (no instrument note for it) and still gets the funk bass engine.
3. **Given** a track with its own ENGINE or THEME, **When** compiled with GENRE, **Then** its engine and material are
   unchanged.
4. **Given** a track whose role the preset does not have (for example KEYS in funk), **When** compiled, **Then** it is
   unchanged and gets no genre note.

### User Story 2 - Unknown or ineffective GENRE is reported (Priority: P2)

**Acceptance Scenarios**:

1. **Given** `GENRE FUNKK`, **When** the plan is validated, **Then** the validator reports `mgl.sem.unknown_genre` with
   "did you mean funk" (AC-2; MG-1396 behaviour kept).
2. **Given** `GENRE FUNK` and only tracks that state everything (ENGINE or THEME, and INSTRUMENT or PROGRAM), **When**
   compiled, **Then** the compile keeps the note that GENRE is recorded and changes no note.

### User Story 3 - Songs without GENRE do not change (Priority: P1)

**Acceptance Scenarios**:

1. **Given** any plan without GENRE, **When** compiled, **Then** the MIDI bytes are identical to before (AC-3).

### Edge Cases

- Two tracks with the same role both take the preset's first entry for that role.
- A track with ROLE DRUMS gets the drum engine only; drums have no instrument program to fill.
- A track whose IN blocks set ENGINE or THEME for some sections keeps its plan: GENRE never adds an engine to a track
  that states material anywhere.
- A track a PATCH writes (hand-written notes) is material too: it takes no engine from GENRE, but may still take the
  preset's instrument when it states none.
- A role-less track (only INSTRUMENT) takes its role from the instrument, as the arrangement already does.
- The new presets of MG-3743 (`industrial_metal`, `metal`) work as GENRE values like every other preset.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With `GENRE <preset>` stated, a track whose role the preset has and which states no ENGINE, no THEME, no IN block with ENGINE or THEME and no PATCH writing it MUST play the preset's engine for that role in every section it plays, as if the plan had
  that ENGINE line.
- **FR-002**: With GENRE stated, a track whose role the preset has, which states no INSTRUMENT and no PROGRAM, and whose
  preset entry names an instrument MUST use that instrument (its program and playable range).
- **FR-003**: Each filled field MUST be reported as a note `mgl.compile.genre_default`, for example
  `track BASS: ENGINE bass_syncopated from GENRE funk` and `track BASS: INSTRUMENT electric_bass (program 33) from GENRE
  funk`; nothing the plan states is overridden.
- **FR-004**: When GENRE fills nothing, the existing `mgl.compile.unrealized` note "GENRE ... is recorded with the song
  and changes no note" MUST stay.
- **FR-005**: An unknown GENRE MUST stay refused by validation with `mgl.sem.unknown_genre` (unchanged).
- **FR-006**: Plans without GENRE MUST compile to identical bytes and diagnostics.
- **FR-007**: The MGL coverage entry, the MGL reference text and the examples MUST say that GENRE fills open engines and
  instruments from the preset.

### Key Entities

- **Genre default**: one filled field (track, field ENGINE or INSTRUMENT, value, genre).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted funk plan compiles with bass program 33 and guitar program 27 and exactly four
  `genre_default` notes (two engines, two instruments).
- **SC-002**: The same plan with PROGRAM 38 keeps 38 and has three notes.
- **SC-003**: The planted no-GENRE plan's MIDI hash equals the hash recorded before the change.
- **SC-004**: An unknown GENRE is refused with a suggestion in 100% of the planted cases.

## Assumptions

- No opt-out keyword is added; stating ENGINE, INSTRUMENT or PROGRAM opts a track out (reversible decision; an
  explicit `NODEFAULTS` can come later).
- REGISTER is not filled: the instrument's playable range already bounds the engines when no REGISTER is stated.
- The preset's groove, tempo, key and form are not applied: the plan states those itself.
- Songs that already state GENRE and leave fields open change (that is the feature); their goldens are updated.
