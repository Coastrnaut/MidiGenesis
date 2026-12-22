# Feature Specification: MG-2996 Evaluation output: marked repeats not penalised, loop-filled length flagged

**Feature Branch**: `feat/spec-ahead-10` (spec directory `2996-mg-2996-cap-evaluation-metrics-cli-evaluate-output-eng`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2996: in the CLI evaluation output, repetition the song marks as written repeats is not penalised (CX012-0124, CX013-0290), and a song whose length is filled by looping is flagged while a developed variant is not (CX016-0007); planted runs must be rejected."

## Scope boundary: what needs a research ruling

The CHART reads repetition metrics (`form.repeated_block_coverage`, `form.section_exact_repeat_share`,
`development.repetition_balance`, `longform.repetition_balance`, `interval.longest_repeat`, `pitch.repeated_ratio`; see
`resources/analysis/range/declaration-v1.json`). Changing how any metric counts a marked repeat would change what the
CHART reads. **That part of AC-1/AC-2 needs a research or owner ruling and is not planned here.** This feature plans
only the advisory evaluation output that is not a metric and not a CHART input: the lead repetition block of
`studio analyze --all` (MG-1264, finding `melody.looping`).

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a documented, reversible default chosen by the agent, not an owner approval.

- Q: What is the trace and how is it given? → A: The export occurrence sidecar of a chart song (`mg.export.occurrences/1`, MG-3677) passed as `studio analyze --all --trace FILE`; notes join by their MG-3676 note id (`midi_id`). Songs without a sidecar (plain MIDI, MGL plans) take the old route.
- Q: When does a bar copy count as marked? → A: When every note of the copying bar is traced to a written note whose event (`<pattern>#<n>`) equals that of the matching note in the copied bar, with a later pass (`repeat`) of the same placement or the same pattern placed again; a derived note counts by its root event. Any untraced or differently traced note makes the copy unmarked.
- Q: Does the trace change anything outside the lead repetition block? → A: No. Every other field of the analyze output, all metric values and the composite are unchanged with or without `--trace`.
- Q: Where does the loop-filled flag go? → A: A `loop_filled` object on each lead entry (`distinct_bars`, `sounding_bars`), present only when flagged, plus one advisory finding `melody.loop_filled` per flagged lead after the `melody.looping` findings; both appear only with `--trace`, so plain outputs stay byte-identical.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Written repeats are not called looping (Priority: P1)

A producer writes a four-bar riff repeated four times on purpose. Today the lead repetition block reports
`melody.looping` because the bars copy each other. With a trace of where the notes came from, the copies that are later
passes of one written pattern are counted as marked repeats and raise no looping finding.

**Why this priority**: AC-1 and AC-2 (the same ask from two reviews).

**Independent Test**: a chart song whose lead plays pattern A four times as written passes: with its trace, zero
`melody.looping` findings and 12 marked bar copies; without the trace, the output is unchanged (one finding).

**Acceptance Scenarios**:

1. **Given** bar copies that are all later passes of one written pattern, **When** the evaluation runs with the trace, **Then** they are reported as marked copies and do not count toward the looping run.
2. **Given** bar copies of material written out by hand (no repeat in the trace), **Then** they still count and the looping finding is raised as today.
3. **Given** no trace, **Then** the output is byte-identical to today.

---

### User Story 2 - Loop-filled length is flagged, development is not (Priority: P1)

A producer reaches a three-minute length by looping the same eight bars. The evaluation output carries one advisory
flag "loop-filled length" for that lead. A version where each return is varied (other pitches, rhythm or transposition)
is not flagged.

**Why this priority**: AC-3.

**Independent Test**: with its trace (no repeat marked, each block written out), a 64-bar lead built from one 8-bar block played 8 times is flagged; the same song with each return
transposed or varied by at least one note per bar is not flagged.

**Acceptance Scenarios**:

1. **Given** a lead whose distinct bars are under half of its sounding bars over at least 16 bars, **Then** the block carries the flag with the counts.
2. **Given** a developed variant, **Then** no flag.
3. **Given** a planted output that flags the developed variant or misses the loop-filled song, **Then** the test rejects it.

### Edge Cases

- A lead with fewer than 16 sounding bars: never flagged.
- Marked copies (with a trace) are not counted as loop filling.
- A melody line taken from several tracks: assessed like a lead, as MG-1264 does.
- A trace that does not match the song (a note of the song without a sidecar row, or a row naming no note): refused with `studio.usage.trace`, never guessed.
- A song that is loop-filled only by marked repeats: not flagged (marked copies are not loop filling).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With a trace, bar copies whose notes are all later passes of the same written pattern MUST be reported as marked copies and MUST NOT count toward the `melody.looping` run.
- **FR-002**: Without a trace the lead repetition output MUST be byte-identical to today.
- **FR-003**: With a trace, each lead MUST carry a loop-filled flag with distinct bars and sounding bars when distinct bars < half of sounding bars and sounding bars >= 16, counting only unmarked copies; otherwise no flag. Exact bar copy is as MG-1264 defines it (onset in bar, duration, pitch; loudness ignored).
- **FR-004**: The flag and marked counts are advisory descriptions, not metrics: no metric value, registry row, CHART input or score changes.
- **FR-005**: Metric-level non-penalisation of marked repeats is out of scope pending a research or owner ruling (see Scope boundary).
- **FR-006**: Read-only, offline, no provider.

### Key Entities

- **Trace**: the song's note-to-written-pattern map (pattern name and pass number per note).
- **Lead repetition (extended)**: marked bar copies, loop-filled flag, distinct bars.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The written-repeat song gives 0 looping findings with its trace and 1 without (backlog.mg_2996.ac01_marked_repeat_not_penalised).
- **SC-002**: The loop-filled song is flagged and the developed variant is not (backlog.mg_2996.ac03_loop_filled_flagged).
- **SC-003**: Planted outputs (marked copies counted; developed variant flagged; loop-filled song not flagged) are rejected (backlog.mg_2996.ac01_planted).
- **SC-004**: The existing lead repetition tests stay green with unchanged outputs.

## Assumptions

- "CLI evaluate output" is the evaluation block of `studio analyze --all`; the advisory MG-1264 block is where repetition is judged in the output.
- The loop-filled thresholds (half, 16 bars) are conventions, uncalibrated, like MG-1264's three copies.

## Notes

- **Needs research or owner ruling**: whether CHART-read repetition metrics should discount marked repeats (AC-1/AC-2 metric part).
- **GUI split (studio window slot)**: showing marked copies and the flag in the studio's analysis view is a separate split.
