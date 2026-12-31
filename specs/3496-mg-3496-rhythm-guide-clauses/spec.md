# Feature Specification: MG-3496 Rhythm guide: downbeat delay, kick budget and swing by region

**Feature**: `3496-mg-3496-rhythm-guide-clauses` · **Created**: 2026-12-13 · **Status**: built and tested on main (gate 4c); research's sentences of 2026-12-25 added on 2026-12-31, in the code and first run green (group-logs/g4p1/test-2.log), no gate yet
**Input**: ledger AC-1..AC-6 of MG-3496 (clauses of MG-1063 its work did not cover); lead 2026-12-12 22:57 EST ("split; build the standalone points first").

## User Scenarios & Testing

### User Story 1 (Priority: P1) Laid-back downbeats

As a producer I want the lead's downbeats 30 ms late without touching anything else, so the groove sits back.

1. **Given** `beat-feel SONG --track lead --delay-beats 1 --delay-ms 30`, **When** the song is exported as MIDI, **Then** only the lead's downbeat notes moved, each by the ticks of 30 ms at the tempo there; other lead notes and the drums are unchanged (AC-1).
2. **Given** a song with notes on beat 2 and on the off-beat eighths, **When** `beat-feel` runs with `--delay-beats 2` and `--swing 0.66`, **Then** beat-2 notes are delayed and the off-beat eighths swung, and no note is both (AC-4).

### User Story 2 (Priority: P1) A bass budget that says what it dropped

1. **Given** `generate --kick-bass --bass-budget 4`, **When** a section needs more bass notes than 4, **Then** a report line names each kick whose bass note was dropped, by bar and beat, and the drum part is the same with and without the budget (AC-2).

### User Story 3 (Priority: P2) Scoped merge in range, swing by region, constant lag

1. **Given** a part with a stated range, **When** new notes are merged into a span of it, **Then** every incoming note lands in the range and notes outside the span and locked notes stay (AC-3; belongs to MG-3969 since 2026-12-22, not a claim of this feature).
2. **Given** regions with their own swing, **When** `beat-feel --regions` runs, **Then** each region is marked done or not done with a reason, and its line counts the locked notes it left alone (AC-5).
3. **Given** a bass late by a constant amount, **When** `bass-lag` runs, **Then** it reports that amount in ticks and ms (AC-6). Three cases: an
   eighth-note bass 24 ticks late with the kick on 1 and 3 at 120 BPM: 24 ticks, 25.0 ms; the same 24 ticks over 120 and then 60 BPM:
   24 ticks, 25.0 to 50.0 ms; a bass 30 ms late over 120 and then 60 BPM: 30 ms, 14 to 29 ticks.
4. **Given** a bass that plays before the kick, **When** `bass-lag` runs, **Then** it says that the lag isn't measured, never that there is none.
5. **Given** a bass that is late by changing amounts, or exactly on the kick, and never before it, **When** `bass-lag` runs, **Then** it says
   "none": there is no constant lag.

### Edge Cases

- A delay over 60 ms or reaching the next half beat at the tempo is refused (`rhythm.delay_ms`, `rhythm.delay_too_long`).
- Locked notes never move (beat feel, swing regions); a locked note in a merge span stays and an incoming note on its tick is left out.
- A region overlapping an earlier done region, with nothing to swing, or with a bad ratio is not done and leaves its notes.
- A budget of 0 is no budget: the guided bass of MG-1063 is unchanged (the budget is applied after every random draw).
- A range under 11 semitones cannot hold every pitch class and is refused (`rhythm_guide.bad_range`).

## Requirements

- **FR-001**: The beat feel delays notes on the chosen beats by milliseconds at the tempo there and swings off-beat eighths; no note is both (AC-1, AC-4).
- **FR-002**: With a bass budget the kick-bass guide drops complementary notes first, then non-accented, then accented kick notes (latest first), and its report names each dropped kick by bar and beat (AC-2). When the note
  budget drops the bass note on a kick, the report names that kick by bar and beat; the drum part itself never changes.
- **FR-003**: A scoped merge replaces the span and folds incoming notes by octaves into the stated range (AC-3). AC-3 (User Story 3 no. 1, FR-003 and
  the merge part of SC-001) belongs to MG-3969 since 22 December and is not a claim of this feature.
- **FR-004**: Swing by region marks each region done or not done with a reason (AC-5). A region line also counts the locked notes it
  left alone; a region in which every off-beat eighth is locked says so.
- **FR-005**: bass-lag reports a constant lag in ticks and ms (AC-6). A lag is constant when at least two bass notes start within a
  quarter beat after a kick, these are at least half of the bass notes or stand at at least half of the kicks, and their distances
  differ by at most 1 tick from the median, or by at most the length of 1 tick from the median in milliseconds. The line gives how
  many of the bass notes were matched. If the tempo changes between matched notes, the line gives the smallest and largest value of
  the measure that is not constant. A constant lag is reported first, also when a bass note stands before a kick. When the lag isn't constant,
  a bass before the kick is reported as not measured, never as no lag. When bass notes were matched, none is before a kick, and the rule
  for a constant lag isn't met or the lag is 0, the reply is "none".
- **FR-006**: Reach: `midigenesis beat-feel`, `midigenesis bass-lag`, `generate --kick-bass [--bass-budget N]` (package keys `kickBass`, `kickBassBudget`, written only when on).

## Success Criteria

- **SC-001**: `core.rhythm_guide_clauses_{delay,budget,apart,regions,lag}` and `cli.beat_feel` pass in the owner's final test run.
  `core.rhythm_guide_clauses_merge` belongs to MG-3969 with AC-3.
- **SC-002**: `core.rhythm_guide` (MG-1063 parity pins) still passes: no budget and no flag give the same songs.

## Assumptions

- The kick is a drum note of MIDI pitch 35 or 36 (General MIDI bass drums), as in the guide of MG-1063.
- The beats of `--delay-beats` are the beats of the bar's written metre, counted from 1.
- The drum part and the bass part are named by the person; a song without a kick or a bass gives "not measured", not an error.

## Clarifications

### Session 2026-12-13

- Q: Which points are standalone (lead: build them first)? → A: all six as core functions; AC-1, AC-2, AC-4, AC-5 and AC-6 are reachable from the command line now. AC-3 (scoped merge) has no route yet: the window's scoped merge and an MCP route are requests.
- Q: Budget per section or per song? → A: per section on the song route (each section's guide), per call in the core.
- Q: How is 30 ms turned into ticks? → A: at the note's own place in the song: 30 ms after the moment at which the note starts, so a tempo change is respected (the code is named in the plan).

### Session 2026-12-23

- Q: Should the requirements name the code that does the work? → A: (reader acac, requirements.md #1) no; FR-001..FR-005 say what a person gets, and the function and type names move to plan.md.

### Session 2026-12-31

Research's sentences of 2026-12-25 (group YOO) are taken over into FR-002, FR-003, FR-004 and FR-005.

- Q: When does a bass play before the kick? → A: a kick has no bass note within a quarter beat after it and one less than a quarter beat
  before it. If the lag isn't constant and there is such a kick, the line says "not measured" and counts these kicks.
- Q: Which ms value stands for a lag that is constant in ms? → A: the middle of the smallest and the largest distance, in whole
  milliseconds; single ticks at two tempos can't show more.
- Q: And without a kick in the drum part, or without a bass note close after any kick? → A: not measured too, because nothing was
  compared.
