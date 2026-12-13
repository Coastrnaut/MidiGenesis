# Feature Specification: MG-3056 Rests and shortened notes are reported apart

**Feature Branch**: `feat/b1000-ai-music-1` | **Created**: 2026-12-12 | **Status**: Draft

**Input**: ledger AC-1: "rests and shortened articulation reported apart"; a planted run where that does not hold must be rejected.

## Background

In 22 of 32 metal and rock files that the AI wrote on 2026-12-12 the guitar rests less than 8% of the time (the lead's count). The evaluation shows density and note lengths, but no value says how long a part is silent. A staccato part and a part that really pauses look alike.

## Clarifications

### Session 2026-12-12 (autonomous defaults, reversible)

- Q: When is silence a rest and when a shortened note? → A: Silence between two notes is a rest when it lasts a beat or more, or half a beat or more and longer than the note before it. Shorter silence belongs to the note before it. Silence before the first and after the last note is rest.
- Q: And silence under a held pedal? → A: The note still sounds, so it is neither; it is counted as "held by the pedal".
- Q: Are these metrics of the registry? → A: No. A new registered metric changes counts, cards and stored results. This is a report beside them, as the expression report is.
- Q: Drums? → A: Left out and named as left out: a drum hit has no length that means anything.
- Q: Where is it shown? → A: `midigenesis analyze`, the MCP tool `evaluate.metrics`, the AI tool `song.metrics` (family `playing`) and the Quality panel. Not in `analyze --all`, whose output is compared byte for byte.

## User Scenarios & Testing

### User Story 1 - See whether a part ever pauses (Priority: P1)

**Independent Test**: planted parts with known silence.

**Acceptance Scenarios**:

1. **Given** quarter notes that each sound for half their place, **When** the song is evaluated, **Then** 0% are rests and 50% shortened notes.
2. **Given** a bar of notes and a bar of silence in turn, **When** it is evaluated, **Then** half is rest and nothing is shortened.
3. **Given** a song with a drum track, **When** it is evaluated, **Then** the drum track is named as left out.

### User Story 2 - The AI gets the same numbers (Priority: P1)

**Independent Test**: compare the numbers of command, MCP tool and song tool.

**Acceptance Scenarios**:

1. **Given** one song, **When** person and AI ask for its evaluation, **Then** both get the same shares per track.

### Edge Cases

- A track without notes: all rest. A song without length: no shares, no division by zero.
- Overlapping notes: silence begins when the last of them ends.
- A bar range or section: only this range counts, and notes that started before it are cut at its start.

## Requirements

- **FR-001**: For every pitched track the report MUST give four shares of the time that add up to 1: sounding, held by the pedal, shortened notes, rest; and the number of rests, of shortened notes and the longest rest in beats.
- **FR-002**: The rule of the clarifications MUST be applied with the beat of the bar in which the silence begins.
- **FR-003**: The report MUST name the rule and its limits as a convention, and the tracks left out.
- **FR-004**: The report MUST be in `analyze`, `evaluate.metrics` (with its track and bar scope; not when a family or ids are asked for), `song.metrics` with family `playing`, and the Quality panel in words.
- **FR-005**: Existing metric values, the registry and `analyze --all` MUST stay as they are.

## Success Criteria

- **SC-001**: Each planted part gives its known shares within 0.001, and the shares of every track add up to 1 within 0.001.
- **SC-002**: A report that swaps rests and shortened notes fails the test.

## Assumptions

- Evidence: `analysis.playing_report` (tests/analysis/playing_report_check.cpp), `mcp` evaluation test, written and compiled, not run; the run is deferred to the final test run.
- The border between rest and shortened note is our convention; no listener was asked.
