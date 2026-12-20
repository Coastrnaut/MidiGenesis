# Feature Specification: Generator preview audition and transition window (MG-1549)

**Feature Branch**: `feat/g-audit-lab`
**Created**: 2026-12-20
**Status**: Draft
**Input**: CAP-0185 (lab tool, musician interact): AC-1 preview audio fast and song unchanged, AC-2 preview non-blocking
and cancellable, AC-3 transition window setting used.

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is a reversible lead default under CLAUDE.md, reported in the agent's summary.

- Q: With an N-bar window, what does thinning compare? → A: the N bars before the boundary against the N bars before
  them (cut at bar 1); with nothing before the window it is not evaluated (reason no_window_before), as today.
- Q: Where is the window length set? → A: as an option of the transition detectors (the analysis that every album and
  lab check calls), reported in each boundary of the report as `window_bars`; the default report keeps its schema and
  bytes, so the field appears only when the window is not 1.
- Q: Which transport role does the audition use? → A: the instrument-preview role the transport already has for short
  auditions, so song playback and candidate auditions take it back as they do today.
- Q: How is "within 1 s" measured? → A: from the click to the transport reporting playback started, for the default
  preview length, with the real preview generator (not a slow test stand-in).
- Q: What if the person changes the seed or parameters and clicks again while a preview is prepared? → A: a click with
  the same request (strategy, seed, parameters, role, bars) cancels; a click with a changed request starts the new
  preview instead (MG-1544's restart behaviour is kept for that case).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hear a generator before using it (Priority: P1)

A musician browsing generators clicks Audition on one and hears its preview through the studio's own playback within a
second, without the open song changing.

**Why this priority**: listening is the point of a preview; today the preview only shows notes.

**Independent Test**: open a song, audition a generator, measure the time from the click to playback start and compare
the song's notes before and after.

**Acceptance Scenarios**:

1. **Given** an open song and a selected generator, **When** Audition is clicked, **Then** playback of the preview starts
   within 1 s of the click and the song's notes, revision and undo history are unchanged.
2. **Given** a preview playing, **When** the person starts song playback, **Then** the song plays (the preview gives up
   the transport as any other audition does).

### User Story 2 - The window stays responsive and a second click cancels (Priority: P1)

While the preview is being prepared the window keeps answering, and clicking the same button again cancels the
preparation; nothing plays afterwards.

**Independent Test**: use a deliberately slow preview; measure the event-loop turnaround while it is prepared; click
again and check that no preview plays or appears.

**Acceptance Scenarios**:

1. **Given** a preview whose preparation takes longer than 1 s, **When** it is prepared, **Then** every event-loop
   turnaround measured during the preparation is under 100 ms.
2. **Given** a preview being prepared, **When** the same Preview or Audition button is clicked again with nothing changed, **Then** the
   preparation is cancelled, the status says so, and its result is never shown or played.

### User Story 3 - Choose the transition window length (Priority: P2)

A person checking section transitions sets how many bars before the boundary the detectors look at; thinning, sweeps
and ramps inside that window are found; the default stays one bar.

**Independent Test**: plant a thinning, a sweep and a ramp two bars before a boundary; with a 1-bar window they are
not found in the last bar only, with a 2-bar window they are.

**Acceptance Scenarios**:

1. **Given** the default settings, **When** the detectors run, **Then** their results are identical to today's.
2. **Given** a 2-bar window and a planted thinning, sweep and ramp across the last two bars before a boundary,
   **When** the detectors run, **Then** each is detected and the boundary reports `window_bars` 2.
3. **Given** a window length outside 1..8 bars, **When** it is set, **Then** it is refused with a clear message.

### Edge Cases

- A window that reaches before bar 1 is cut at bar 1; thinning then has nothing to compare with and is not evaluated
  when the window starts at bar 1.
- Auditioning with no transport (headless tool use) previews notes only and says that audio is unavailable.
- Auditioning while a candidate audition plays: the preview takes over the transport like any other audition.
- A cancelled preview that finishes later is discarded.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The generator browser MUST offer an Audition action that prepares the selected generator's preview and
  plays it through the studio transport.
- **FR-002**: Auditioning MUST NOT change the open song (notes, revision, undo history).
- **FR-003**: Playback MUST start within 1 s of the click for the default preview length.
- **FR-004**: Preparation MUST NOT block the window: event-loop turnaround stays under 100 ms during preparation.
- **FR-005**: A second click on the same button while preparing, with the same request, MUST cancel the preparation; a cancelled result is
  never shown or played.
- **FR-006**: The transition detectors MUST accept a window length in whole bars, 1..8, default 1, and look for
  thinning, sweep and ramp over that window before the boundary.
- **FR-007**: With the default window the detectors' results MUST be identical to the current behaviour.
- **FR-008**: A report made with a window other than 1 MUST give `window_bars` on each boundary; the default report is
  byte-identical to the current one.

### Key Entities

- **Preview audition**: one preparation of a generator's preview, its state (preparing, cancelled, playing, done) and the
  click-to-play time.
- **Transition window**: the number of bars before a boundary that the detectors inspect.

## Success Criteria *(mandatory)*

- **SC-001**: Preview playback starts within 1 s of the click in 100% of test runs, and the song is unchanged.
- **SC-002**: No event-loop turnaround during a slow preparation exceeds 100 ms; a second click cancels in 100% of runs.
- **SC-003**: Planted two-bar transitions are found with a 2-bar window; default-window results match the current ones
  on the existing detector checks.
- **SC-004**: Each acceptance criterion has a named backlog test with a planted negative.

## Assumptions

- MG-1544's asynchronous preview is the base; the studio transport already supports short auditions that yield to song
  playback.
- Audio output itself is outside the test (offscreen tests check that the transport was loaded and started).
- No new dependency (decision 324).
