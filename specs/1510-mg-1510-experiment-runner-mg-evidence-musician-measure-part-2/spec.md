# Feature Specification: One melody, harmonised by several families, side by side

**Feature Branch**: `feat/b1000-evidence-1` (ledger id MG-1510)

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1510 AC-2: the same melody can be harmonised by methods from several families and
compared side by side. Fails when all results come from one family."

## Background

The studio has three families of methods that choose chords themselves: progressions (for example falling fifths), tonal
plans (for example a pivot modulation) and a walk on a chord graph. Each can only be tried alone. There is no way to put
the same melody over the result of each and compare them.

## Clarifications

### Session 2026-12-12

Autonomous defaults (reversible decisions, nobody was asked).

- Q: The methods do not read the melody. How do they harmonise it? → A: Each method is tried with several seeds, and the
  try whose chords hold the largest share of the melody's sounding time is kept. The report says so plainly.
- Q: Which families count? → A: Those that choose chords: progression, tonal and graph. Voicing and accompaniment
  methods only arrange given chords and are left out.
- Q: How is it compared by ear? → A: One MIDI file per family with the unchanged melody and the new chords. Two of them
  can be loaded in the studio's A/B playback.
- Q: Is the share of chord tones a quality score? → A: No. It is a fit measure, and the report says it is not a judgement.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Compare families on one melody (Priority: P1)

A musician gives a song and the number of its melody track and gets one harmonisation per family, with a table.

**Why this priority**: it is the whole feature.

**Independent Test**: CTest `evidence.harmonise_families`.

**Acceptance Scenarios**:

1. **Given** an eight-bar melody in C major, **When** the comparison runs, **Then** the report has rows from at least two
   families and one file per family that gave a result.
2. **Given** these files, **When** their melody is compared with the input, **Then** start, length, pitch and loudness of
   every note are the same in all.
3. **Given** the same input and seed, **When** it runs twice, **Then** all files are the same byte for byte.

---

### User Story 2 - One family is not a comparison (Priority: P1)

**Why this priority**: it is the failure case named in the acceptance text.

**Independent Test**: CTest `evidence.harmonise_one_family_refused`.

**Acceptance Scenarios**:

1. **Given** a choice of methods from one family only, **When** the comparison starts, **Then** it is refused with a
   reason and nothing is written.
2. **Given** a song for which all methods but those of one family refuse, **When** it runs, **Then** it ends as refused
   and nothing is written.

### Edge Cases

- A method refuses (for example too few bars, or it needs given chords): it is listed with its reason, not hidden.
- The melody track is empty, is a drum track or does not exist: an error that names the track.
- The output folder already has files: refused, nothing is overwritten.
- Pauses in the melody do not count for the fit.
- The melody is longer than 64 bars: an error that gives its length.
- A named method does not exist or does not choose chords: an error that names it.
- A path with a sealed name ("holdout"): refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The comparison MUST take one song file and one melody track, and try every method of the three families, or
  the methods a person names.
- **FR-002**: Each method MUST be tried with the same number of seeds (default 8, 1 to 64), and the best fit kept; equal
  fits keep the lower seed.
- **FR-003**: The fit MUST be the share of the melody's sounding time in which the melody note is also one of the
  sounding chord's notes, whatever the octave.
- **FR-004**: The report MUST list every method with its family, the seeds tried, the kept seed, the fit and, per
  bar, the names of the notes sounding at its start, or the reason of its refusal.
- **FR-005**: The best method of each family MUST be written as a MIDI file with the unchanged melody and the chords.
- **FR-006**: Fewer than two families with a result MUST end as a refusal, and nothing is written.
- **FR-007**: The report MUST say that the methods do not read the melody, that a family with more methods gets more
  tries, and that the fit is not a judgement of quality.
- **FR-008**: The same input, choice and seed MUST give the same bytes. Nothing is sent anywhere.

## Success Criteria *(mandatory)*

- **SC-001**: One call gives results from at least two families for an eight-bar melody.
- **SC-002**: 100% of the melody notes are the same in every file.
- **SC-003**: A choice from one family is refused every time.

## Assumptions

- The song file is a standard MIDI file with metre and key, at most 64 bars long.
- Listening happens in the studio or a player; this feature plays nothing.
