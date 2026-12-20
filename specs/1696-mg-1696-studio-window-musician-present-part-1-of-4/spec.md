# Feature Specification: Fallback engine announced per section (MG-1696 AC-1)

**Feature Branch**: `feat/g-studio-window-3`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-1696 AC-1 (CAP-0247; AC-2..AC-7 were split to MG-3780, MG-3781 and MG-3782): when a section is written by
a fallback engine, the studio tells the person per section which engine was asked for and which played. Test
`backlog.cap_0247.ac01_fallback_engine_announced_per_section` [fail: the fallback plays silently].

## Already met (evidence)

The song engine already falls back when the requested engine fails in a section (MG-636): the next engine of the role's
fallback chain writes the section, or the section is left silent when none can. The compose report records each case
(track, section, engine asked for, engine that played) and the command line prints it (`fallback: ...` lines of
`midigenesis generate`). What is not met: the studio's compose path (the Compose wizard and the simple compose page)
and the offline Write of the brief panel keep that report to themselves, so the fallback plays silently.

## Clarifications

### Session 2026-12-20

- Q: Where does the person read the fallback lines after a studio compose? → A: In the window's notice list (each line one notice) and the status line, which says how many sections fell back; no dialog interrupts playback (lead default, reversible).
- Q: Are the lines kept with the song when it is saved? → A: No. They describe one compose run; saving them would change the song file, which FR-005 forbids.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person learns which engine really played (Priority: P1)

A musician composes a song in the studio. In one section the engine the style asks for cannot write the part (for
example the section is too short for it). The studio must say, for that section, which engine was asked for and which
engine played instead, or that the part was left silent.

**Independent Test**: compose, offline, a song whose requested lead engine fails in a short intro, and read the
studio's notices after the job ends.

**Acceptance Scenarios**:

1. **Given** a compose request whose lead engine fails in the intro, **When** the compose job completes in the studio,
   **Then** the studio shows one notice line for the intro naming the section, the track, the engine asked for and the
   engine that played.
2. **Given** a fallback in which no engine could write the section, **When** the job completes, **Then** the line says
   the section was left silent.
3. **Given** a compose with no fallback, **When** the job completes, **Then** no fallback notice is shown.
4. **Given** the brief panel's offline Write with a fallback, **When** the result is shown, **Then** the result text
   carries the same lines.

### Edge Cases

- Several tracks fall back in the same section: one line per track and section.
- A failed or cancelled compose job: nothing is announced (no music reached the song).
- The same section label used twice in the form: each occurrence is announced as the compose report lists it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For every fallback in a completed studio compose, the studio MUST show one line naming the section, the
  track, the engine asked for and the engine that played, or "left silent" when none played.
- **FR-002**: The lines MUST follow the compose report's order (track order within the song's section order).
- **FR-003**: A compose with no fallback MUST show no fallback line.
- **FR-004**: The offline Write result of the brief panel MUST include the same lines.
- **FR-005**: The announcement MUST NOT change the composed music (notes, metadata or saved song are unchanged).
- **FR-007**: After a compose with fallbacks the status line MUST say how many sections fell back, so the person knows to read the notices.
- **FR-006**: The wording MUST come from one shared, window-independent helper so every studio route uses the same text.

## Success Criteria *(mandatory)*

- **SC-001**: In the test song, 100% of the reported fallbacks appear as notice lines, each naming both engines.
- **SC-002**: 0 fallback lines for a compose without fallback.
- **SC-003**: `backlog.cap_0247.ac01_fallback_engine_announced_per_section` passes offline (no provider, no network).

## Key Entities

- **Fallback announcement**: section label, track name, engine asked for, engine that played (empty = left silent).

## Assumptions

- "The studio" is the studio window's compose routes (Compose wizard and simple compose page, which share one compose
  job) and the brief panel's offline Write. AI plan routes compose through the same job and get the lines too.
- Notices are the window's existing notice list and status line; no new dialog.
- Engine ids are shown as the catalogue names them.
