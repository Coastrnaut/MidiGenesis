# Feature Specification: The studio screen says why the oscillator plays (extends MG-062)

**Feature Branch**: `feat/r7-g006-privacy` (spec folder `specs/2300-mg-2300-extends-mg-062-local-llm-connection`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2300 (extends passed MG-062 Local LLM connection; rule-8 addition, source R8-027).
AC-1: show the active audio renderer fallback reason on the studio screen [extension]. Test backlog.r8_027.ac01 [fail:
planted: MG-062 behaviour reverted to its passed state, so this ask fails]." Started under owner decisions 311 and 323
(group R7-G006).

## Clarifications

### Session 2026-12-22

Autonomous run (CLAUDE.md "work autonomously"): each answer is the recommended default, recorded as a reversible lead
decision.

- Q: Which play status wording is shown on a fallback? → A: "<transport description> (original oscillator synth;
  FluidSynth cannot be used: <cause>)", where <cause> is the resolution's cause text without the "using the original
  oscillator instruments" suffix; the opening words stay as today so existing checks for "original oscillator synth"
  still hold.
- Q: Does "fell back" cover both an explicitly selected and an automatic, configured FluidSynth? → A: Yes; both count as
  a fallback (the resolution's own fell-back flag). Automatic with nothing configured, and the oscillator chosen, are
  not fallbacks.

## Context

When the musician presses Play in the studio window, the status bar names the sound source in brackets: the original
oscillator synth or FluidSynth with its version. When FluidSynth was configured (automatic source) or explicitly
selected but cannot be used (library missing or not loadable, SoundFont missing or not approved), the studio falls back
to the original oscillator. The reason is shown today only inside the Instrument preview dock; the studio screen's play
status says "original oscillator synth" with no word on why, so a musician who expected FluidSynth cannot tell from the
main screen that it fell back, or why.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Play names the fallback and its cause (Priority: P1)

A musician has configured a FluidSynth library that cannot be loaded. They press Play in the studio window. The status
bar names the active sound source (the original oscillator synth) and, in plain words, that FluidSynth could not be
used and why (the same cause the Instrument preview dock shows).

**Why this priority**: this is the whole residual of AC-1.

**Independent Test**: an offscreen studio window with a temporary settings file that names a library path that does not
exist; Play is triggered; the status text contains the oscillator name and the fallback cause.

**Acceptance Scenarios**:

1. **Given** a configured FluidSynth library that cannot be loaded, **When** the musician presses Play, **Then** the
   status bar names the original oscillator synth and says FluidSynth cannot be used, with the cause text.
2. **Given** the same window, **When** the status text of the old behaviour (the renderer name only) is checked by the
   same test, **Then** the check fails (planted fault).

---

### User Story 2 - No false warning when nothing fell back (Priority: P1)

A musician who never configured FluidSynth, or who chose the original oscillator, presses Play. The status bar names
the original oscillator synth with no fallback warning and no cause text.

**Why this priority**: a warning when nothing went wrong would teach the musician to ignore it.

**Independent Test**: an offscreen studio window with default settings; Play; the status text names the oscillator and
contains no fallback wording.

**Acceptance Scenarios**:

1. **Given** default settings (no FluidSynth configured), **When** Play is pressed, **Then** the status names the
   original oscillator synth and contains no "cannot be used" text.

### Edge Cases

- FluidSynth in use: the status keeps naming FluidSynth with its version, unchanged (not testable without a real
  library; covered by the unchanged branch of the status text).
- Play refused (nothing audible, render failure): the existing refusal messages are unchanged.
- A very long cause (a full file path): it is shown as given; the status bar's own elision rules apply.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When Play starts in the studio window and the sound source fell back from a configured or selected
  FluidSynth to the original oscillator, the status message MUST name the original oscillator synth and state that
  FluidSynth cannot be used, followed by the fallback cause (the same cause text the Instrument preview dock shows), in
  the form "<transport description> (original oscillator synth; FluidSynth cannot be used: <cause>)". Both an explicitly
  selected and an automatic, configured FluidSynth that cannot be used count as a fallback.
- **FR-002**: When nothing fell back (oscillator chosen, FluidSynth not configured, or FluidSynth in use), the status
  message MUST keep today's wording with no fallback text.
- **FR-003**: The change MUST NOT alter what is rendered or played, MIDI or audio exports, stored songs, settings,
  goldens or any other status message.
- **FR-004**: The feature MUST make no network connection, provider call or download; the test uses a library path that
  does not exist and no SoundFont. The cause text (which may contain a local path the person chose) is shown on screen
  only; it is not written to a log, a record or any outbound content.
- **FR-005**: The CTest test `backlog.r8_027.ac01` MUST check FR-001 and FR-002 in an offscreen studio window and MUST
  fail when the play status shows only the renderer name on a fallback (planted fault).

### Key Entities

- **Play status message**: the transient status-bar text shown when Play starts; names the transport state and the
  active sound source, and on a fallback the cause.
- **Fallback cause**: the plain-words reason FluidSynth could not be used, already produced by the sound-source
  resolution (MG-294/MG-514).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 1 of 1 fallback scenarios the play status names the oscillator and the cause; in 1 of 1 no-fallback
  scenarios it contains no fallback text.
- **SC-002**: The planted renderer-name-only status is caught by the test (1 of 1).
- **SC-003**: Zero outbound connections and zero changed goldens.

## Assumptions

- "Studio screen" is the studio main window's status bar at Play, the place the musician looks when sound starts.
- The fallback cause text is the existing one from the sound-source resolution; no new wording of causes is invented.
- Although the parent id is MG-062 (local LLM connection), the ledger's acceptance for this residual is about the audio
  renderer fallback; the spec follows the acceptance as written.
