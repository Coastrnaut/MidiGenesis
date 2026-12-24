# Feature Specification: Chord fit per note segment, by count and by duration

**Feature Branch**: `feat/spec-ahead-9` (spec ahead)
**Feature id**: MG-3375 (Full-review group DRAFT-10a, 4 asks; scheduling group R7-G099, studio CLI)
**Created**: 2026-12-22
**Status**: Draft
**Input**: DRAFT-10a "Chord fit split at chord boundaries by sounding duration": a held or tied note is judged against
every chord it sounds over, weighted by duration, and the person can see each segment.

## What exists on main

- MG-2039 (pass): each note is followed over its whole sounding span and judged against every chord under it, as one
  time-weighted share per track (`span_chord_tone_time` in `studio adherence`, beside the onset reading
  `chord_tone_time`; test `evaluation.chord_fit_span`).
- Missing: (a) the segments themselves, so a person can see that a held E over C then G was judged twice, against C
  and against G; (b) a count reading beside the duration one, so a long suspension against many short chord tones
  shows both views (DRAFT-10a AC-2).

## Clarifications

### Session 2026-12-22

Autonomous run; each answer is the recorded default (reversible lead-level choice, spec ahead).

- Q: Are two abutting notes of the same pitch ("tied" in notation) joined into one held note? → A: no; each stored
  note is judged on its own, as MG-2039 does; a tie written as one long note is one note.
- Q: Does the count reading count notes or segments? → A: covered segments, so a held note over two chords counts
  twice, once per chord.
- Q: What does `note` index mean? → A: the 0-based position of the note in its track's stored note order.
- Q: What does the text output show with `--segments`? → A: one line per track: "segments N, chord tones by count X,
  by time Y"; the segments themselves only in JSON.

### Session 2026-12-23 (after the independent reading)

- Q: Is a chord that is written again (the same chord, a new event) a cut? → A: yes, as in MG-2039's walk; the note then
  has two segments and counts twice.
- Q: What else does the text output print with `--segments`? → A: first the verdict of the report ("outcome pass", or
  "outcome fail: FIELD, FIELD"), then the track lines and nothing else; the whole report stays available with `--json`
  (there the same lines stand in `text`). Without `--segments` nothing changes.
- Q: Two tracks may have the same name; how is a segment's track told apart? → A: segments and, with `--segments`, the
  track rows carry `track_index`, the track's 0-based place in the song (as `studio theory harmony-notes` gives it).
- Q: What does MCP answer to `segments` without `plan`? → A: a refusal (`mcp.evaluate.brief`): without a plan there is no
  `instrument` that could carry them, and an answer that leaves them out without a word would mislead.
- Q: Which public page names this? → A: docs/cli/README.md (`studio adherence`) and docs/mcp/README.md
  (`evaluate.adherence`).

- Q: In what order are segments listed? → A: by track (score order), then note index, then segment start.

## Which source ask each criterion stands for

| AC | Source ask | What it adds | Covered by |
|----|-----------|--------------|------------|
| AC-1 | CX002-0028 (construct checks) | A held note is split at chord boundaries and each part judged against its own chord. | US1 |
| AC-2 | CX007-0146 (lab fit.py) | The per-segment details are shown, not only the track share. | US1 |
| AC-3 | CX013-0050 (metric card song.melody_chord_tone_time) | Count-based and duration-based fit are both reported. | US2 |
| AC-4 | CX015-0214 (style bands) | The frozen onset values and their 0.5 line stay unchanged. | US1, US2 |

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See each segment of a held note (Priority: P1)

A person asks for the segments of a song's chord fit. A melody E held over a bar of C and a bar of G shows two
segments: the first judged against C (a chord tone), the second against G (not a chord tone), each with its length.

**Why this priority**: a single onset verdict hides that half of the held note clashes.

**Independent Test**: a two-bar fixture (C major bar, G major bar, no planned tensions, melody E held over both bars)
run with
`--segments` lists exactly two segments for that note, chord C with `chord_tone` true and chord G with `chord_tone`
false, each one bar long.

**Acceptance Scenarios**:

1. **Given** the held-E fixture, **When** the person runs `studio adherence --segments`, **Then** `chord_fit.segments`
   holds two entries for the note: {chord C, chord_tone true, ticks one bar} and {chord G, chord_tone false, ticks one
   bar}.
2. **Given** a note that sounds partly where no chord sounds, **When** segments are listed, **Then** that part is a
   segment with `chord` null and `chord_tone` null (not judged), matching `uncovered_ticks`.
3. **Given** any song, **When** the person runs `studio adherence` without `--segments`, **Then** the output is byte
   for byte what it is today.
4. **Given** no plan, **When** an assistant calls `evaluate.adherence` with `segments` true, **Then** it is refused with
   `mcp.evaluate.brief` (FR-005).

### User Story 2 - Count and duration side by side (Priority: P1)

A person compares how many parts of the notes fit with how much of their time fits.

**Why this priority**: one long suspension and many short chord tones look the same in a single number.

**Independent Test**: a fixture with a C major chord over two bars and no planned tensions, one whole-bar melody F
(not a chord tone) and eight eighth-note chord tones in the next bar, gives a duration share of 0.5 and a count share of 8/9.

**Acceptance Scenarios**:

1. **Given** that fixture, **When** run with `--segments`, **Then** the track shows `span_chord_tone_time` 0.5 and
   `span_chord_tone_count` 0.888889 (8 of 9 covered segments on chord tones).
2. **Given** a song in which no note crosses a chord change, **When** run with `--segments`, **Then** the count share
   is the share of covered notes on a chord tone.

### Edge Cases

- A note of zero length: no segment (as MG-2039 skips it).
- A chord written again (the same chord, a new event) also cuts the note, so it counts twice.
- A track without any covered segment: `span_chord_tone_count` is null and its text line says "not judged".
- Two chords sharing a tick range (overlapping chord events): the chord sounding is the one the onset reading picks
  (the last by stable start), as in MG-2039.
- A song without a chord map: `segments` is an empty list and each track's `span_chord_tone_count` is null with the
  existing reason "no chord map".
- A song with many notes: every segment is listed; no cap (the output is read by tools; the text output gives the
  count only).
- Percussion and unpitched tracks: no segments (as MG-2039).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio adherence` MUST accept `--segments`; with it, `chord_fit.segments` MUST list, per pitched track
  in score order and per note in track order, each part of the note between consecutive cut points (the note's ends and
  every chord start or end inside it), with track, track_index, note index, pitch, start, end, ticks, chord {symbol,
  start} (null when none) and chord_tone (null when no chord).
- **FR-002**: With `--segments`, each track MUST also carry `span_chord_tone_count` = chord-tone segments / covered
  segments (null when nothing is covered), beside `span_chord_tone_time` (MG-2039) = ticks on chord tones / covered ticks (null
  when nothing is covered) and `track_index`, and the text output MUST give the outcome and one line per track with
  the segment count and both shares (Clarifications Q4 and session 2026-12-23).
- **FR-003**: The segments MUST add up to the existing totals: the ticks of covered chord-tone segments equal
  the ticks on chord tones, of covered segments the covered ticks, of uncovered segments the uncovered ticks of MG-2039
  (`uncovered_ticks` in the output).
- **FR-004**: Without `--segments` the output of `studio adherence` and of MCP `evaluate.adherence` MUST be unchanged;
  the onset values, the 0.5 line and the frozen E29 reading MUST NOT change.
- **FR-005**: MCP `evaluate.adherence` MUST accept `segments` (boolean) with the same effect on `instrument`; `segments`
  true without `plan` MUST be refused with `mcp.evaluate.brief`.
- **FR-006**: No metric registry row is added (decision 325); this is adherence output only.

### Key Entities

- **Segment**: one part of one note under one chord (or under none).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The held-E fixture gives exactly two segments with the stated chords and verdicts.
- **SC-002**: The count fixture gives 0.5 by duration and 8/9 by count.
- **SC-003**: The adherence fixtures under tests/fixtures/r6_adherence and the command outputs without the flag are
  byte-identical to today.
- **SC-004**: Segment ticks add up to the MG-2039 totals on every fixture.

## Assumptions

- The chord at a tick and the chord-tone rule are MG-2039's (and so the onset reading's): a chord tone is a pitch
  class of the chord or the root plus a planned tension, so the fixtures declare no tensions.
- The chord symbol is the stored symbol text of the chord event, empty when the song stores none.
- The studio window's view of segments goes to the studio window slot as a split.
