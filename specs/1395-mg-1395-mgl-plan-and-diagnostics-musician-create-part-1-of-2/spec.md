# Feature Specification: Song length and metre on the command line

**Feature Branch**: `feat/language-lane-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1395. `midigenesis generate` accepts a length in bars and a metre; the written song has
exactly that length in that metre, and a value outside the supported range is refused before anything is written."

## Clarifications

### Session 2026-12-12

Resolved with reversible defaults under the standing autonomy rule, no owner question.

- Q: How does a form of another length become 48 bars? → A: Each section keeps its share, rounded to groups of 4 bars
  where the total allows it, else 2, else 1; no section disappears.
- Q: What is the shortest length? → A: One bar per section of the form. A shorter one is refused, not cut.
- Q: Which wins, the preset's metre or `--meter`? → A: `--meter`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Ask for an exact length and metre (Priority: P1)

A musician needs a 48-bar waltz and says so when generating.

**Independent Test**: generate with `--bars 48 --meter 3/4` and read the written file.

**Acceptance Scenarios**:

1. **Given** `--bars 48 --meter 3/4`, **When** a song is generated, **Then** it has exactly 48 bars and one metre, 3/4.
2. **Given** only `--bars 48`, **When** a song is generated, **Then** it has 48 bars in the preset's metre, with the
   preset's sections in the same order.
3. **Given** neither, **When** a song is generated, **Then** the file is byte-identical to the one made before this
   feature.

### User Story 2 - Be told what is not possible (Priority: P1)

**Independent Test**: generate with a length and a metre outside the range and look for files.

**Acceptance Scenarios**:

1. **Given** a length or metre outside the supported range, **When** the command runs, **Then** it ends with a named
   error that states the range, and neither the MIDI file nor the project exists.

### Edge Cases

- A length shorter than one bar per section of the form is refused; the error names the smallest possible length.
- A length or metre that is not written as a number or as N/D is a usage error.
- `--form` with `--bars`: the form gives the sections and their proportions, the length gives the total.
- A song generated with a length can be reproduced from its saved settings.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The command MUST accept a total length in bars, from one bar per section up to 2048.
- **FR-002**: The command MUST accept a metre N/D, N from 1 to 64 and D one of 1, 2, 4, 8, 16, 32, 64; it replaces the
  metre of the preset.
- **FR-003**: The song MUST have exactly the stated length. Every section of the form stays, in order, at least one bar
  long, and keeps its share of the length as closely as whole groups of 4, 2 or 1 bars allow.
- **FR-004**: A value outside the range MUST end the command with a named error before any file is written.
- **FR-005**: The stated length and metre MUST be part of the saved settings, so that the song can be generated again.
- **FR-006**: Without the new options every output MUST stay byte-identical.

### Key Entities

- **Song settings**: now with an optional total length.

## Success Criteria *(mandatory)*

- **SC-001**: For 3 presets with `--bars 48 --meter 3/4` the written files have 48 bars and the metre 3/4 in 3 of 3 cases.
- **SC-002**: In 100% of the out-of-range cases the named error appears and 0 files are written.
- **SC-003**: All recorded hashes of generated songs are unchanged.

## Assumptions

- Length is counted in bars, not in seconds. A length in seconds is a different request.
- The studio window and the tools for agents keep their own ways to set a length.
