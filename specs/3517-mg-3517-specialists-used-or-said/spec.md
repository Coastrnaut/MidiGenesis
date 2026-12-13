# Feature Specification: An AI song says which specialists did not work on it

**Feature Branch**: `feat/b1000-ai-music-1` (ledger id MG-3517)

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-3517: AI songs use the harmony, percussion, counterpoint and expression specialists, or say that
they do not."

## Background

The studio's role list names 20 roles. Nine of them are specialists. When the AI makes a song, five specialists work on it: form,
melody, bass, rhythm and orchestration. The harmony, percussion, counterpoint and expression specialists do not. Nothing told
the person that. Someone who reads "harmony specialist: plan progressions" in the role list may believe that it shaped the song,
and may blame it for weak chords. This feature makes the song's result say it.

## Clarifications

### Session 2026-12-12

Autonomous defaults (reversible decisions, nobody was asked).

- Q: Should the four start to work on an AI song? → A: Not here. It would change every AI song and share the same 32 requests
  among 17 roles instead of 13. Whether songs get better is a question for a measurement. This feature only says what is true.
- Q: Where is it said? → A: In the studio's final message of the song, in the role list, in the result of
  `studio song create` and `studio song status`, and in the guide for the AI composer.
- Q: What about `studio song create`, which runs no role at all? → A: It says that, for all four.
- Q: What is given as the reason? → A: Who does that part instead, for example the plan and the music theorist for the chords.
- Q: What if the flow runs one of them later? → A: The list is computed from the roles of the session that ran, so it then says
  "run".
- Q: And a role that was planned but skipped because the steps were used up? → A: "Not run", with that reason.
- Q: The paid-run client? → A: Unchanged. Its result already holds the order of the roles, and its fields are registered.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See who worked on the song (Priority: P1)

A person reads, when the song is finished, which of the four specialists did not work on it, and who did that part.

**Why this priority**: the role list promises more than the song got.

**Independent Test**: make an AI song with a scripted model; read the final message.

**Acceptance Scenarios**:

1. **Given** an AI song in the studio, **When** the generation is finished, **Then** the message names the harmony, percussion,
   counterpoint and expression specialists as not run, with the reason.
2. **Given** `studio song create` up to the step generate, **When** it ends, **Then** its result has four entries with
   `run: false` and the reason that this command runs no role.
3. **Given** a session whose role list contains the harmony specialist, **When** the list is made, **Then** that entry says
   `run: true`.

### User Story 2 - The role list and the guide say the same (Priority: P2)

**Independent Test**: open the role list without a song and select the harmony specialist.

**Acceptance Scenarios**:

1. **Given** the role list, **When** one of the four is selected, **Then** its details say that it does not work on an AI song.
2. **Given** the role list, **When** the melody specialist is selected, **Then** there is no such line.
3. **Given** the AI composer guide, **When** the part about the roles is read, **Then** it names the four and who does their part.

### Edge Cases

- The generation is cancelled or fails: the list is still made from the roles that were planned; a role that never came up is not
  called "run".
- The step budget ends before a role: "not run", with that reason.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The result of an AI song MUST list the harmony, percussion, counterpoint and expression specialists, each as run or
  not run, and each that did not run with a reason.
- **FR-002**: The list MUST be computed from the roles that the session really had and the roles it skipped, not from a fixed text.
- **FR-003**: The studio MUST show it in the final message of the song; `studio song create` (from the step generate on) and
  `studio song status` (when a song was made) MUST give it as `specialists`.
- **FR-004**: The role list and the AI composer guide MUST NOT leave the impression that one of the four works on an AI song.
- **FR-005**: The notes, the requests and the budget of an AI song MUST stay as they are (the same 13 roles in the same order, at most 32 requests).

### Key Entities

- **Specialist entry**: role, run (yes or no), reason (only when not run). See [contracts/specialists.md](contracts/specialists.md).

## Success Criteria *(mandatory)*

- **SC-001**: For the roles of today's AI song the list has exactly four entries, all not run, each with a reason that names who
  does the part.
- **SC-002**: For a session that has one of the four, exactly that one is "run"; a planted list that says "run" for a role outside
  the session is told apart by the test.
- **SC-003**: The role order of an AI song is the same 13 roles as before.

## Assumptions

- Evidence: CTest `ai.song_specialists_said` (new), `gui.ai_song_flow`'s program `test_ai_song_flow` and
  `test_role_catalog_panel` (extended). Written, not run; the run is deferred to the final test run.
- No provider is contacted for this list, and nothing is sent again.
