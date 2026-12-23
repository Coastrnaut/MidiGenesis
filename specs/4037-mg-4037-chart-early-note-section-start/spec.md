# Feature Specification: an early note at a section's first beat (MG-4037)

**Feature Branch**: `fix/mg-4037-early-note`
**Created**: 2026-12-22
**Status**: Draft
**Input**: A pattern with a negative `late` (allowed -50 to 50) whose first note falls on a section's first step starts a
few ticks before the section, and the whole chart is refused with "a note of section ... starts outside its bars". Two
finished songs of the Music lane are lost to it.

## Clarifications

### Session 2026-12-22

Resolved with documented defaults (lead brief, no owner questions):

- Q: Does a derived note (LAYER or derive line) copied from an early note count as early? → A: Yes, by its parent's push
  minus its own `later` shift; whatever reaches before the section beyond that is not its own `late` and is refused.
- Q: How often is the first-section remark given? → A: Once per section and lane, only when a pushed start lies before
  tick 0.
- Q: Which bar does an early note use when its written step is a later bar's first step inside the same section? → A: The
  bar that holds its pushed start, as today (that note never reached the refusal, so its output stays byte-identical).
- Q: Does lane humanising (`loose`) change the decision? → A: No; the bar check uses the pattern time before humanising,
  as today, and the existing clamp at tick 0 stays.
- Q: What does the refusal name when the bar is unknown? → A: The tick and the section's bar range ("starts at tick T,
  outside its bars 1..N"), plus lane, pattern and section.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - an early note in a later section (Priority: P1)

A person writes a pattern with `late=-20` and places it in the second section, so its first note sits on the section's
first beat. The chart builds. The note belongs to the second section's first bar (that bar counts as used and the
section table counts the note), and it sounds 20% of a sixteenth early, at the very end of the first section.

**Why this priority**: this is the failure that refuses finished songs.

**Independent Test**: build a synthetic two-section chart with such a pattern in section 2; it builds, the note's start
is the section start minus the push, and section 2's row and bar 1 hold it.

**Acceptance Scenarios**:

1. **Given** a two-section chart whose section 2 opens with a `late=-20` pattern note on step 1, **When** it is built,
   **Then** it is not refused, the note starts `kStep * 20 / 100` ticks before section 2, and section 2's table row
   counts it and no "no notes start in bar 1" remark is given for section 2.
2. **Given** the same chart and the same pitch still sounding in section 1 on that lane, **When** it is written to MIDI,
   **Then** the earlier note ends where the early note starts (the writer's same-pitch trim): the two never overlap and no
   note of zero length is written.

---

### User Story 2 - an early note in the song's first section (Priority: P1)

The same pattern opens the song. There is no earlier section to sound in, so the note starts at tick 0, and one remark
says so (section, lane, and that the note was moved to the song's start).

**Independent Test**: a one-section chart with a `late=-30` pattern note on step 1 builds, the note starts at tick 0,
and the remark is in the problems.

**Acceptance Scenarios**:

1. **Given** a chart whose first section opens with a `late=-30` pattern note, **When** it is built, **Then** the note
   starts at tick 0, belongs to bar 1, and a song-level remark names the section and the lane.

---

### User Story 3 - other notes outside their bars are still refused (Priority: P1)

A note that falls outside its section's bars for any reason other than its own `late` (for example a derived note moved
earlier by a layer, or a note on a step a placement does not cover) is still refused. The refusal now names the lane,
the bar and the pattern, so the person can find it.

**Independent Test**: a chart whose note lands before its section without a negative `late` is refused with a message
that names lane, bar and pattern.

**Acceptance Scenarios**:

1. **Given** a note outside its section's bars that is not early by its own `late`, **When** the chart is built,
   **Then** it is refused and the message names the section, the lane, the pattern and the bar.

### Edge Cases

- A note early by its own `late` at a later bar's first step inside the same section already falls in the previous
  bar of that section and is counted there, as today (unchanged, byte-identical).
- A note pushed early by more than its own `late` (its written step is itself outside the section) is refused.
- A derived lane (LAYER, derive lines) copies an early note: the copy is early by the same amount, minus any `later`
  shift, and is treated like its parent; a copy that lands earlier than that is refused.
- TAKE lanes: literal notes are not affected; a TAKE whose kept edge notes meet an early note keeps today's checks.
- Pitch bends of a lane and section markers are written at the same ticks as today; the early note does not move them.
- A mute (`MUTE`) from bar 1 of the section silences an early note of that section, found by its written time.
- Locks (protected lanes, sections and channels of chart-write) are unchanged: the writer is not changed, and it sees the
  early note in the section it belongs to.
- Lane humanising (`loose`) can already move a note a few ticks before its section; that path is unchanged.
- The grid view (`grid_`) plays no `late`, so no note is early there.
- chart-extract and write: an extracted chart written back gives the same notes (the early note stays in its section).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A pattern note whose start lies before its section only because of its own negative `late` MUST belong to
  the section bar that holds its written (unpushed) step: that bar counts as used and the section table counts the note.
- **FR-002**: Such a note MUST sound at its pushed time, also when that time is inside the previous section.
- **FR-003**: In the song's first section such a note MUST start at tick 0, and one song-level remark per section and
  lane MUST say "section \"S\": a note of lane L in bar 1 is pushed before the song's start by late=N; it starts at the
  song's start".
- **FR-004**: A note outside its section's bars for any other reason MUST still be refused; the message MUST name the
  section, the lane, the pattern and the bar or tick ("a note of lane L (pattern P) in section \"S\" starts at tick T,
  outside its bars 1..N").
- **FR-005**: A chart that builds today MUST give byte-identical output after this change: the same exit code, MIDI
  bytes and standard error (its diagnostics and remarks) of `midigenesis midi-export`, in both dialects, with and without
  `--sound-programs`. This is proved over every existing chart fixture against a table written by the binary of main
  9a930de72b.
- **FR-006**: The writer's same-pitch rule MUST keep an early note and a same-pitch note of the previous section on the
  same lane from overlapping, and no zero-length note is written.
- **FR-007**: Lane bends, TAKE notes, section markers, locks and the chart-extract and write round trip MUST behave as
  today for every chart. Extracting the early section's lane and writing it back unchanged MUST give the same MIDI bytes,
  with the early note still in its own section.

### Key Entities

- **Early note**: a pattern note with negative `late` whose pushed start lies before its section's first tick; it keeps
  the push amount in ticks so the bar check can tell it from other outside notes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The two synthetic charts of the failure shape (early note in a later section, early note in the first
  section) build; before the change both are refused.
- **SC-002**: Every existing chart fixture gives the same output bytes before and after the change (0 differences).
- **SC-003**: A note outside its bars that is not early by its own `late` is refused, and the message names lane, bar
  and pattern.
- **SC-004**: The planted fault "the early note is counted into the previous section" makes the tests fail.

## Assumptions

- `late` stays limited to -50..50 of a sixteenth, so an early note moves at most half a sixteenth.
- The two lost songs are reproduced from their replies only to confirm the error; no file from the paid-run folders is
  written or committed, and the tests use synthetic charts only.
- The remark wording in FR-003 is new text; a chart that builds today never gives it (it was refused before).
