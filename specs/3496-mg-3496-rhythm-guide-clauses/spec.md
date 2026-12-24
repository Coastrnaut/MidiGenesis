# Feature Specification: MG-3496 Rhythm guide: downbeat delay, kick budget and swing by region

**Feature**: `3496-mg-3496-rhythm-guide-clauses` · **Created**: 2026-12-13 · **Status**: Implemented, standalone points (tests written, not run)
**Input**: ledger AC-1..AC-6 of MG-3496 (clauses of MG-1063 its work did not cover); lead 2026-12-12 22:57 EST ("split; build the standalone points first").

## User Scenarios & Testing

### User Story 1 (Priority: P1) Laid-back downbeats

As a producer I want the lead's downbeats 30 ms late without touching anything else, so the groove sits back.

1. **Given** `beat-feel SONG --track lead --delay-beats 1 --delay-ms 30`, **When** the song is exported as MIDI, **Then** only the lead's downbeat notes moved, each by the ticks of 30 ms at the tempo there; other lead notes and the drums are unchanged (AC-1).
2. **Given** `--delay-beats 2` with `--swing 0.66`, **Then** beat-2 notes are delayed and the off-beat eighths swung, and no note is both (AC-4).

### User Story 2 (Priority: P1) A bass budget that says what it dropped

1. **Given** `generate --kick-bass --bass-budget 4`, **When** a section needs more bass notes than 4, **Then** a report line names each kick whose bass note was dropped, by bar and beat (AC-2).

### User Story 3 (Priority: P2) Scoped merge in range, swing by region, constant lag

1. **Given** a scoped merge into a part with a stated range, **Then** every incoming note lands in the range and notes outside the span and locked notes stay (AC-3).
2. **Given** regions with their own swing, **Then** each region is marked done or not done with a reason (AC-5).
3. **Given** a bass late by a constant amount, **Then** `bass-lag` reports that amount in ticks and ms (AC-6).

### Edge Cases

- A delay over 60 ms or reaching the next half beat at the tempo is refused (`rhythm.delay_ms`, `rhythm.delay_too_long`).
- Locked notes never move (beat feel, swing regions); a locked note in a merge span stays and an incoming note on its tick is left out.
- A region overlapping an earlier done region, with nothing to swing, or with a bad ratio is not done and leaves its notes.
- A budget of 0 is no budget: the guided bass of MG-1063 is unchanged (the budget is applied after every random draw).
- A range under 11 semitones cannot hold every pitch class and is refused (`rhythm_guide.bad_range`).

## Requirements

- **FR-001**: The beat feel delays notes on the chosen beats by milliseconds at the tempo there and swings off-beat eighths; no note is both (AC-1, AC-4).
- **FR-002**: With a bass budget the kick-bass guide drops complementary notes first, then non-accented, then accented kick notes (latest first), and its report names each dropped kick by bar and beat (AC-2).
- **FR-003**: A scoped merge replaces the span and folds incoming notes by octaves into the stated range (AC-3).
- **FR-004**: Swing by region marks each region done or not done with a reason (AC-5).
- **FR-005**: bass-lag reports a constant lag in ticks and ms (AC-6).
- **FR-006**: Reach: `midigenesis beat-feel`, `midigenesis bass-lag`, `generate --kick-bass [--bass-budget N]` (package keys `kickBass`, `kickBassBudget`, written only when on).

## Success Criteria

- **SC-001**: `core.rhythm_guide_clauses_{delay,budget,merge,apart,regions,lag}` and `cli.beat_feel` pass in the owner's final test run.
- **SC-002**: `core.rhythm_guide` (MG-1063 parity pins) still passes: no budget and no flag give the same songs.

## Clarifications

### Session 2026-12-13

- Q: Which points are standalone (lead: build them first)? → A: all six as core functions; AC-1, AC-2, AC-4, AC-5 and AC-6 are reachable from the command line now. AC-3 (scoped merge) has no route yet: the window's scoped merge and an MCP route are requests.
- Q: Budget per section or per song? → A: per section on the song route (each section's guide), per call in the core.
- Q: How is 30 ms turned into ticks? → A: at the note's own place in the tempo map (`secondsToTick(tickToSeconds(t) + ms)`), so a tempo change is respected.

### Session 2026-12-23

- Q: Should the requirements name the code that does the work? → A: (reader acac, requirements.md #1) no; FR-001..FR-005 say what a person gets, and the function and type names move to plan.md.
