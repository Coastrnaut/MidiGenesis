# Feature Specification: MG-2999 Pedal, gate and overlap are counted

**Feature Branch**: `feat/b1000-ai-music-1` | **Created**: 2026-12-12 | **Status**: Draft

**Input**: ledger AC-1: "pedal, gate and overlap counted; bounds shown"; a planted run where that does not hold must be rejected.

## Background

The playing report of MG-3056 says how long a part is silent. It does not say how the notes are played: tied together, cut short, smeared by the pedal. A piano part with the pedal down all the time and one without look the same.

## Clarifications

### Session 2026-12-12 (autonomous defaults, reversible)

- Q: What is the gate? → A: The length of a note divided by the distance to the next start in the same track. 1 = tied to the next note, below 1 = shortened, above 1 = overlapping. Notes that start together count once, with the longest of them. The last note has no next start and is not counted.
- Q: What is an overlap? → A: A note that still sounds when a later note of the same track starts. Notes that start together are a chord, not an overlap; together means within a sixteenth of a quarter note after the first of them, so that a strummed or humanized chord stays one chord. The same pitch struck again while it sounds is counted apart, because many instruments cut or double it.
- Q: When is the pedal down? → A: From a controller 64 value of 64 or more until the next value below 64, or the end of the song.
- Q: Which bounds? → A: The report names the limits it uses: pedal 64, gate 0.5 (clearly shortened) and 1 (tied), together within 1/16 of a quarter note, and that they are conventions.

## User Scenarios & Testing

### User Story 1 - How is a part played (Priority: P1)

**Independent Test**: planted parts with known pedal, gate and overlap.

**Acceptance Scenarios**:

1. **Given** quarter notes of half length, **When** the song is evaluated, **Then** the lowest, middle and highest gate are 0.5 and no overlap is counted.
2. **Given** notes that each last a quarter of a beat into the next one, **When** it is evaluated, **Then** every note but the last is an overlap.
3. **Given** two pedal presses that cover half the song, **When** it is evaluated, **Then** 2 presses and a pedal share of 0.5 are shown.
4. **Given** chords whose notes start a few ticks apart, **When** it is evaluated, **Then** no overlap is counted and the gate is that of the chord.
5. **Given** any report, **When** it is read, **Then** the bounds stand beside the numbers.

### Edge Cases

- A pedal that is never released: down until the end. Repeated values of 64 or more: one press.
- One note or none: no gate, said as unknown and never as 0.

## Requirements

- **FR-001**: The playing report MUST add per pitched track: pedal presses, share of the time with the pedal down, lowest, middle and highest gate, notes with a gate below 0.5, overlaps, and overlaps of the same pitch.
- **FR-002**: A gate without a next note MUST be absent, not 0.
- **FR-003**: The bounds MUST be shown with the numbers everywhere the report is shown.
- **FR-004**: The numbers MUST appear in the same four places as the report of MG-3056; existing metrics stay as they are.

## Success Criteria

- **SC-001**: Each planted part gives its known numbers: counts exactly, shares and gates within 0.001.
- **SC-002**: The same part without its pedal, its overlap or its short notes gives 0 for that number, so a report that ignores one of them fails.

## Assumptions

- Evidence: `analysis.playing_articulation` (tests/analysis/playing_report_check.cpp), written and compiled, not run; the run is deferred to the final test run.
- The bounds are conventions, not measured with listeners.
