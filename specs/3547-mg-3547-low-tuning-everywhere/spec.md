# Feature Specification: Low tunings everywhere

**Feature Branch**: `feat/b1000-album-app`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-3547: the last places that still know only the usual range of a role. In a song in Drop D, Drop C sharp or Drop C (MG-3538) every function that changes, plans or checks notes
uses the range of the song's tuning.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: What is wrong today? → A: The song check accepts the low notes, but a phrase from the AI, a mutation, a crossover, a variation, the register planner and the voice checker still use the
  usual range: they lift the riff by an octave, never write low notes, or report them.
- Q: Which songs change? → A: Only songs whose plan names a tuned instrument. Every other song gives the same notes as before.
- Q: Do the programs that compare recorded results change? → A: No. Their songs have no tuning.
- Q: Which rule? → A: The one of MG-3538 amendment 001, for every role.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Work on a low song without losing the low notes (Priority: P1)

The musician asks for a new phrase, a variation or a mutation of the bass in a Drop C song and gets notes that may go down to C1.

**Why this priority**: a riff that jumps up an octave after an edit is the kind of fault that makes the tuning useless.

**Independent Test**: run each function on one made-up Drop C song and on the same song without the tuning.

**Acceptance Scenarios**:

1. **Given** a Drop C song whose bass plays C1 to D2, **When** a pedal note, a crossover repair or a register move is made, **Then** notes from C1 on stay where they are.
2. **Given** the same song without a tuning, **When** the same is done, **Then** the result is the one of today.

### User Story 2 - No false reports (Priority: P2)

**Why this priority**: a wrong warning costs trust and repair requests.

**Independent Test**: read the low song with the voice checker and the register plan.

**Acceptance Scenarios**:

1. **Given** the low song, **When** the voices are checked, **Then** the range of the bass starts at C1 and no low note is reported.
2. **Given** the plan of the low song, **When** registers are planned, **Then** the bass may start at C1.

### Edge Cases

- Drums: no tuning applies.
- A song with two tuned instruments: the lower tuning counts for the whole song, as in MG-3538.
- A role other than bass and guitar with a tuned sound: lower end of the tuning, upper end of the role.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Phrases from the AI, mutations, crossovers and their repairs, variations of the export, the register planner, the register plan of the plan language, the voice checker and the orchestration report
  MUST use the range of the song's tuning.
- **FR-002**: All of them MUST take it from one function.
- **FR-003**: A song without a tuning MUST give byte-identical results.
- **FR-004**: No new option, no network, no stored field.

## Success Criteria *(mandatory)*

- **SC-001**: In each place named in FR-001, a low note that the song check accepts is neither moved nor reported.
- **SC-002**: 0 differences for songs without a tuning.

## Assumptions

- Places that only choose a program for a new part, or describe the list of instruments, keep the usual instruments.
