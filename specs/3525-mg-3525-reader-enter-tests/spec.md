# Feature Specification: MIDI reader refusals and the Enter key have tests

**Feature**: MG-3525 | **Created**: 2026-12-12 | **Status**: Draft
**Source**: RP-672, AC-1 and AC-2. Nearest: MG-1601 (limits named with numbers), MG-586 (start screen), MAC-RUN-011 (Enter on macOS).

## Background

Three refusals of the MIDI reader (a last time that is too late, a text that is too long, a system message that is too long) had no test before
MG-1601, and no test says that nothing is imported. Four lists of the Studio do something when Enter is pressed on the current row: the instrument browser,
the tree of the Panels tab, the recent songs of the start screen and the results of the settings search. Only the start screen has a test for it. On macOS lists
do not report Enter by themselves; five other views were fixed there, these four were not.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Which Enter keys count? → A: Return and the Enter key of the number pad
- Q: What does "nothing is imported" mean for a test? → A: No song comes back from any of the three ways to open a file
- Q: Is macOS part of this item? → A: Yes, the four lists get the same small fix as the five before

## User Scenarios & Testing

### User Story 1 - A broken file never gets in (Priority: P1)

A musician opens a file that claims an impossible length. It is refused and the song stays as it is.

**Why this priority**: a refusal without a test can disappear unnoticed.

**Independent Test**: open one small made file for each refusal.

**Acceptance Scenarios**:

1. **Given** a file of at most 32 KiB that goes past the latest time, the longest text or the longest system message, **When** it is opened, also
   with "open anyway", or imported as a song folder, **Then** it is refused with `midi.tick_overflow`, `midi.meta_too_large` or
   `midi.sysex_too_large` and there is no song.

### User Story 2 - Enter works in the lists (Priority: P1)

A person who uses only the keyboard presses Enter on a row.

**Why this priority**: without it the row cannot be opened without a mouse.

**Independent Test**: press Return and the Enter key of the number pad in each of the four lists.

**Acceptance Scenarios**:

1. **Given** an instrument in the browser, **When** Enter is pressed, **Then** it is auditioned once.
2. **Given** a panel in the tree of the Panels tab, **When** Enter is pressed, **Then** the panel is open and has the keyboard focus.
3. **Given** a recent song on the start screen, **When** Enter is pressed, **Then** that song is open.
4. **Given** a result of the settings search, **When** Enter is pressed, **Then** its setting has the keyboard focus.
5. **Given** a made list that ignores Enter, **When** the same check looks at it, **Then** the check fails.

### Edge Cases

- Enter on a group of the Panels tree, on a missing song or on "no setting matches" opens nothing, as before.
- With a modifier key held, macOS keeps its own meaning of Enter, as in the five views fixed before.

## Requirements

### Functional Requirements

- **FR-001**: For each of the three refusals a test MUST open one file of at most 32 KiB and see the code and no song, in the plain and the
  lenient way and in the import into a song folder.
- **FR-002**: Return and the number pad's Enter MUST run the action of the current row in the four lists, on Windows, Linux and macOS.
- **FR-003**: The check of FR-002 MUST fail for a list that ignores Enter; a test MUST show this with a planted list.
- **FR-004**: Nothing else in the four lists may change; on Windows and Linux the program is unchanged.

### Key Entities

- **List with an action**: a list or tree whose current row can be opened, loaded or played.

## Success Criteria

- **SC-001**: 3 of 3 refusals and 4 of 4 lists have a test.
- **SC-002**: The planted list makes the check fail.

## Assumptions

- "The panels" are the tree of the Panels tab; lists inside single panels have their own tests or are outside this item.
- The reader itself is not changed.
