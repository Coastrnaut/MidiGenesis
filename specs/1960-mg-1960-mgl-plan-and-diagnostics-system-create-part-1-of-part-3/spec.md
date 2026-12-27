# Feature Specification: Chord-tone-fit alarm in compiler diagnostics

**Feature Branch**: `feat/r7-g050-mgl`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1960 (CAP-0408 part 3, artifact MGL compiler diagnostics). AC-3: "The alarm fires when
harmony.chord_tone_ratio is above the upper edge of the style's calibrated band (for pop 0.97), and is advisory only. No
new numeric threshold. Bands are engine-calibrated, not a quality target, so the alarm text says so. Phrase-end marking
follows CAP-0410 AC5."

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, recorded as a reversible lead decision.

- Q: Where does the alarm show? → A: Everywhere compile diagnostics show (mgl validate/compile, studio, MCP), since it is a compile note; no new command or flag.
- Q: How is the value compared and printed, given 0.9705 would print as 0.97? → A: The unrounded value is compared with the edge; both are printed with three decimals (for example "1.000 is above the upper edge 0.970").
- Q: Which computation gives the value? → A: The current catalogued metric computation of the compiled song (the one `analyze` reports), never the legacy v1 one.
- Q: Does the alarm run on every compile, at a cost? → A: Only when GENRE names a profile with a chord-tone band whose upper edge is below 1.00; other compiles do no extra work.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A plan whose notes sit on chord tones more than its style's songs do gets an advisory note (Priority: P1)

A planner (the person or the AI) compiles a plan that declares a GENRE. When the compiled song's share of on-beat notes
that are chord tones is above the upper edge of that genre's calibrated band, the compile reports one advisory note that
names the value, the edge and the genre, and says that the band describes what the engine's own songs of that style do,
not a quality target. The song compiles as before.

**Why this priority**: it is the whole acceptance criterion.

**Independent Test**: compile a GENRE pop plan whose on-beat notes are all chord tones (ratio 1.0 > 0.97): one note
appears, the compile succeeds and the notes are the same as without the alarm.

**Acceptance Scenarios**:

1. **Given** a GENRE pop plan with chord-tone ratio 1.0, **When** it compiles, **Then** exactly one note with code
   `mgl.compile.chord_tone_fit` appears, its message names 1.000, 0.970 and pop and says "advisory" and "engine-calibrated,
   not a quality target", and the compile succeeds.
2. **Given** the same plan, **When** compiled with and without the alarm logic, **Then** the compiled MIDI notes are equal.

### User Story 2 - No alarm where none is due (Priority: P1)

**Why this priority**: an alarm at the edge, without a GENRE or without a band would be a new threshold or noise.

**Independent Test**: compile plans at or below the edge, without GENRE, and with a genre whose band is missing or whose
edge is 1.00: no `mgl.compile.chord_tone_fit` note, and their diagnostics are unchanged.

**Acceptance Scenarios**:

1. **Given** a plan without GENRE (any ratio), **When** it compiles, **Then** no alarm.
2. **Given** a GENRE whose profile has no chord-tone band, or whose upper edge is 1.00, **When** it compiles, **Then** no alarm.
3. **Given** a song whose ratio equals the edge exactly, **When** checked, **Then** no alarm ("above" is strict).
4. **Given** a song without chords or without on-beat pitched notes (the metric is unknown), **When** it compiles, **Then** no alarm.

### Edge Cases

- A compile that fails (error diagnostics) gets no alarm: there is no song to measure.
- The alarm says nothing about phrase ends: phrase-end marking is CAP-0410 AC5, built by MG-1966.
- The value is the catalogued metric `harmony.chord_tone_ratio` as `analyze` reports it, not a new measure.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a compiled plan declares GENRE and that genre's profile has a `harmony.chord_tone_ratio` band, the
  compile MUST compare the song's `harmony.chord_tone_ratio` (known values only) with the band's upper edge.
- **FR-002**: When the value is strictly above the edge, the compile MUST add exactly one note diagnostic with the
  registered code `mgl.compile.chord_tone_fit` at the GENRE statement, naming the value and the edge (three decimals; the unrounded value is
  compared) and the genre id. The compile measures only when the band's upper edge is below 1.00.
- **FR-003**: The message MUST say the note is advisory and that the band is engine-calibrated, not a quality target.
- **FR-004**: The alarm MUST NOT change the compiled song, the compile outcome or any other diagnostic.
- **FR-005**: No alarm without GENRE, without a band, at or below the edge, for an unknown metric, or for a failed compile.
- **FR-006**: No new numeric threshold: the edge comes only from the existing calibrated band.
- **FR-007**: The code MUST be in the MGL diagnostic registry with severity note (MG-1407 stable code and name), and the
  generated catalogues MUST be regenerated.
- **FR-008**: The CTest test `mgl.chord_tone_fit_alarm` MUST pass and MUST catch the planted faults: a ratio above the
  edge with no alarm, and an alarm at exactly the edge.

### Key Entities

- **Calibrated band**: the existing per-genre metric range (low, high, basis) of MG-635.
- **Chord-tone-fit note**: code, message, path `/genre`, severity note.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A GENRE pop plan with ratio 1.0 yields exactly 1 alarm note and compiles successfully.
- **SC-002**: 0 alarms for each of: no GENRE, ratio at the edge, ratio below the edge, edge 1.00, unknown metric.
- **SC-003**: Compiled notes with and without the alarm path are identical (0 differing notes).
- **SC-004**: The planted faults make `mgl.chord_tone_fit_alarm` fail.

## Assumptions

- The genres with a chord-tone band are those of MG-635; bands with an upper edge of 1.00 can never alarm.
- The value is read from the full catalogued metric computation of the compiled song.
- Existing goldens of GENRE plans change only if their ratio is above the edge; any such change is reported.
