# Feature Specification: the chart writer never writes a zero-length note silently

**Feature Branch**: `feat/mg-3716-3718-v4-gates`
**Created**: 2026-12-19
**Status**: Draft
**Input**: MG-3726, research P2 (proposals-20261219; evidence s9-mg3716.md: 77 of 1,013 §9 files carry same-tick
zero-length notes, and in the locked genres 51 of 70 of them are refused at C0 by fault_rise or gate_term). The chart
writer refuses or diagnoses a zero-duration note; it never writes one silently.

## Clarifications

### Session 2026-12-19

- Q: Should the writer refuse, drop or diagnose a zero-length note? → A: Diagnose and keep writing it. Refusing or
  dropping would break MG-3714's faithful round trip of a source file that holds such notes; the named warning makes
  every one visible (research P2 allows "refuses or diagnoses"; reversible lead decision).
- Q: One diagnostic per note or per lane? → A: Per lane, with count and first tick, so a file with hundreds of them stays
  readable.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A zero-length note is named (Priority: P1)

A person exports a chart (`midi-export`, `chart export`, the studio) whose verbatim notes (TAKE lines, MG-3714, made by
`chart-import` from a MIDI file that already holds zero-length notes) include a note of length 0. Today the writer
writes its note-on and note-off on the same tick with no word. They need a named diagnostic so the zero-length note is
seen, counted and traceable, while the export stays faithful to its source.

**Independent Test**: a planted chart with one TAKE note of length 0.

**Acceptance Scenarios**:

1. **Given** a chart with one zero-length TAKE note in lane L at tick T, **When** it is built or exported, **Then** the
   diagnostics hold one warning with code `chart.write.zero_length_note` naming lane L, the count 1 and tick T (AC-1).
2. **Given** a lane with three zero-length notes, **Then** one diagnostic for that lane gives the count 3 and the first
   tick.
3. **Given** a chart with no zero-length note, **Then** no such diagnostic appears and its exported bytes are unchanged.

---

### User Story 2 - The v1 400 census (Priority: P1)

Research needs to know whether the current build writes zero-length notes for the v1 400 funk charts.

**Acceptance Scenarios**:

1. **Given** the 400 v1 MGChart sources exported by the branch build, **When** each MIDI file is read back, **Then** the
   count of written zero-length notes is reported (expected 0, AC-2), with the count of `chart.write.zero_length_note`
   diagnostics.

### Edge Cases

- A pattern-written (non-verbatim) note shorter than 5 ticks is already dropped by the writer's same-pitch trim and is
  never written; it is not a zero-length note and gets no diagnostic.
- A zero-length note is still written as before (note-on, then note-off on the same tick, after it), so a no-op
  import/export round trip keeps its bytes (MG-3714); the diagnostic makes it visible.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Building a chart with verbatim notes of length 0 MUST add, per lane, one warning diagnostic with code
  `chart.write.zero_length_note` whose message names the lane, the number of such notes and the first tick.
- **FR-002**: The written MIDI bytes MUST stay as before (no silent drop or lengthening); only the diagnostic is new.
- **FR-003**: Charts without zero-length notes MUST give the same diagnostics and bytes as before.
- **FR-004**: The diagnostic MUST reach every caller that lists chart diagnostics (`chart check`, export reports, MCP
  chart tools), with severity warning, so no export is refused by it.
- **FR-005**: Any moved golden or fixture MUST be versioned explicitly in this spec's notes (AC-3).

### Key Entities

- **Zero-length note**: a verbatim (TAKE) note whose length is 0 ticks.
- **Diagnostic** `chart.write.zero_length_note`: severity warning, song-level, message
  `lane NAME: N zero-length notes written (note-on and note-off on the same tick), first at tick T`.

## Success Criteria *(mandatory)*

- **SC-001**: The planted test (mgl.chart_zero_length_diagnostic) shows the diagnostic with lane, count and tick, and none
  for a clean chart.
- **SC-002**: The census of the v1 400 reports the count of zero-length notes written (counts only) in the combined §9
  rerun record.
- **SC-003**: No golden or fixture moves, or each that moves is listed with its new version.

## Assumptions

- Verbatim notes are the only source of written zero-length notes: pattern notes below 5 ticks are dropped by the
  writer. The v1 400 charts carry no TAKE lines.
- Offline, deterministic; no new CLI options.
