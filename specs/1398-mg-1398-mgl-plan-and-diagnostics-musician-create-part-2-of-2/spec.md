# Feature Specification: Decompile returns the plan the song was made from

**Feature Branch**: `feat/language-lane-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1398. `midigenesis mgl decompile` of a project made from an MGL plan returns a plan that
names the original ENGINE, THEME and harmony references of each track, so recompiling it with the same seed gives the same
notes."

## Clarifications

### Session 2026-12-12

Resolved with reversible defaults under the standing autonomy rule, no owner question.

- Q: Where does the plan come from? → A: The project keeps the plan it was compiled from. It is not guessed from notes.
- Q: What if the song was edited after compiling? → A: Then the kept plan no longer describes it. Decompile writes the
  exact notes as before and says in a warning why the plan was not used.
- Q: Can a user still get the note-by-note form? → A: Yes, with `--notes`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Get the plan back (Priority: P1)

A musician compiled a plan to a project, lost the plan text and wants to go on working at plan level.

**Independent Test**: compile a plan with engines, themes and harmony to a project, decompile it, compile the result with
the same seed and compare the two songs.

**Acceptance Scenarios**:

1. **Given** a project compiled from a plan, **When** it is decompiled, **Then** the text names the same engines, themes
   and harmonies for each track as the plan.
2. **Given** that text, **When** it is compiled with the same seed, **Then** the song has the same notes.

### User Story 2 - Never get a wrong plan (Priority: P1)

**Independent Test**: change one note of the project and decompile it.

**Acceptance Scenarios**:

1. **Given** a song that differs from what its kept plan gives, **When** it is decompiled, **Then** the result has the
   exact notes of the song and a warning says that the plan was not used.

### Edge Cases

- A project without a plan (older, generated or imported from MIDI) is decompiled note by note, as before.
- A MIDI file carries no plan and is decompiled note by note, as before.
- A kept plan that no longer compiles is treated like a plan that does not match.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A project written from an MGL plan MUST keep the plan's text in canonical form.
- **FR-002**: Decompile MUST return the kept plan when compiling it with the project's seed gives exactly the project's
  song.
- **FR-003**: Otherwise decompile MUST return the exact notes, and, if a plan was kept, a warning with its own code.
- **FR-004**: Decompile MUST offer an option that always gives the exact notes.
- **FR-005**: The song data, its hashes and the project files without a plan MUST stay byte-identical.

### Key Entities

- **Project**: now with an optional plan text beside the song.

## Success Criteria *(mandatory)*

- **SC-001**: For the test plan, 100% of the engine, theme and harmony names return and the recompiled song is identical.
- **SC-002**: After a one-note change, 0 plan-level statements return and the warning appears.

## Assumptions

- Saving a project again from another tool drops the plan. Decompile then works as it did before this feature.
