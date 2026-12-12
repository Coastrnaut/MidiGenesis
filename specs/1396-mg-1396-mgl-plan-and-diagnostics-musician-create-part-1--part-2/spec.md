# Feature Specification: A stated genre in an MGL plan

**Feature Branch**: `feat/language-lane-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1396. A plan may state a GENRE; validation checks it against the known preset ids, the
compiled record keeps it, and analyze reports the stated genre and whether it matches the brief's genre."

A *brief* is the short order for a song (genre, tempo, length and so on). A *preset id* is a genre name the product
knows, as `midigenesis presets` lists them.

## Clarifications

### Session 2026-12-12

Resolved with reversible defaults under the standing autonomy rule, no owner question.

- Q: Where does the brief come from? → A: From a file named with `--brief`, the brief record or the brief file of the
  studio. A project compiled from a plan holds no brief of its own.
- Q: May the genre change the music? → A: No. It is recorded and compared only.
- Q: How are the two genres compared? → A: As preset ids. The brief may use the id or the preset's name, in any case; a
  brief genre that is no preset never matches.
- Q: Is `GENRE` a reserved word? → A: No, for the same reason as `PRESSURE` (MG-1393).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - State the genre in the plan (Priority: P1)

A musician, or a model that writes plans, says which genre a plan is meant to be.

**Independent Test**: validate one plan with a known and one with a misspelled genre.

**Acceptance Scenarios**:

1. **Given** a plan with `GENRE POP`, **When** it is validated and compiled, **Then** it is accepted and the saved
   project records the genre `pop`.
2. **Given** a plan with `GENRE POPP`, **When** it is validated, **Then** it is refused with a named error that suggests
   `pop`.
3. **Given** the same plan with and without its genre, **When** both are compiled with the same seed, **Then** the two
   MIDI files are byte-identical.

### User Story 2 - Compare the song with its brief (Priority: P1)

**Independent Test**: compile a plan with a genre to a project and analyze it with two briefs.

**Acceptance Scenarios**:

1. **Given** a project compiled from a plan with `GENRE POP` and a brief that asks for pop, **When** it is analyzed with
   the brief, **Then** the report names the stated genre, the brief's genre and says that they match.
2. **Given** a brief that asks for techno, **When** it is analyzed, **Then** the report says that they do not match.
3. **Given** no brief, **When** it is analyzed, **Then** the report names the stated genre and says nothing about a match.

### Edge Cases

- `GENRE` twice is refused like every other single statement.
- A section, theme or track named `GENRE` in an existing plan keeps working.
- A brief without a genre, or a plan without one, gives no match result.
- A brief file that cannot be read or is no brief ends the command with an error and no report.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A plan MUST be able to state one genre in its text form and in its JSON form; formatting and reading it
  again MUST keep it.
- **FR-002**: Validation MUST refuse a genre that is not a known preset id, with a named error and, where one is close, a
  suggestion.
- **FR-003**: The compiled song record MUST keep the stated genre; a project saved and opened again still has it.
- **FR-004**: The genre MUST NOT change a note or any byte of the MIDI file.
- **FR-005**: The analysis MUST report the stated genre, and with a brief the brief's genre and whether they match.
- **FR-006**: Every plan that was valid before MUST stay valid, and a report of a song without a stated genre and without
  a brief MUST stay as it was.

### Key Entities

- **Stated genre**: one preset id in lower case.

## Success Criteria *(mandatory)*

- **SC-001**: For 1 plan and 2 briefs, the report is right in 2 of 2 cases.
- **SC-002**: The MIDI files of the plan with and without its genre differ in 0 bytes.
- **SC-003**: A misspelled genre is refused in 100% of the test cases, and nothing is written.

## Assumptions

- The genre is a statement about the plan. Choosing engines or a score profile from it is not part of this feature.
