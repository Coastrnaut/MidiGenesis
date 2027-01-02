# Feature Specification: The first launch shows the start screen

**Feature Branch**: `feat/specs-done-0101`

**Created**: 2027-01-01

**Status**: Done earlier under MG-586; this spec was written afterwards

**Input**: MG-1701, AC-3: "On first launch the start screen appears with compose with AI focused and the provider state shown
as not connected." [fail: the first launch opens the editor, or shows a connected state.]

## Background

Nothing is built under this id. MG-586 ("Start screen", passed) did the work and has a spec of its own,
`specs/586-mg-586-start-screen`. This spec states only what MG-1701 asks and where the proof is.

## Clarifications

### Session 2027-01-01

Autonomous run: recommended defaults taken, nobody was asked.

- Q: What is a first launch? → A: A start with fresh settings and no song. The start screen also comes at later starts without a song, until the person turns it off.
- Q: What does "not connected" mean here? → A: The words on the start screen say so, and it is true: no provider is contacted before the person chooses.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The first thing a musician sees (Priority: P1)

A musician opens the studio for the first time. The start screen asks how to begin, the key focus is on Compose with AI, and
the screen says that no provider is connected.

**Why this priority**: it is the way into the program, and the person must know that nothing was contacted yet.

**Independent Test**: start the studio with fresh settings and without a song; read the screen, the focus and the state.

**Acceptance Scenarios**:

1. **Given** fresh settings and no song, **When** the studio starts, **Then** the start screen is shown in front of the editor.
2. **Given** that start screen, **When** the person has done nothing yet, **Then** Compose with AI has the key focus.
3. **Given** the same moment, **When** the person reads the provider state, **Then** it says "Not connected", and no provider
   may be contacted.

### Edge Cases

- The studio starts with a song: no start screen; the song is what the person asked for.
- The person chose "don't show again" earlier: no start screen. That isn't a first launch.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: On a start with fresh settings and no song, the studio MUST show the start screen in front of the editor.
- **FR-002**: Compose with AI MUST have the key focus when the start screen appears.
- **FR-003**: The start screen MUST show the provider state as "Not connected" until the person chooses, and no provider may be
  contacted before that.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At 100% of first launches the start screen is the first thing shown, never the bare editor.
- **SC-002**: At that moment the focus is on Compose with AI, the state reads "Not connected" and 0 contacts are allowed.

## Assumptions

- The check of focus and state opens the studio window inside the test and calls its launch step; a second check starts the
  program's own start routine and sees the start screen there. No test starts the packaged program for this.
- No planted fault is asked for: the criterion is about which screen opens, not one of the five risk areas (decision 494).
  The consent rule behind FR-003 belongs to MG-585 and is proved there.
