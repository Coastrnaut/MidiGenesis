# Feature Specification: A plan that ends exactly on a cue time (MG-2339)

**Feature Branch**: `feat/spec-ahead-5` (spec directory `2339-mg-2339-extends-mg-152-harmony-language`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2339 (R8-066; unit CX008-0077), a rule-8 addition to the passed MG-152 harmony language, started under
owner decisions 311 and 323 (scheduling group R7-G061, evaluation). AC-1: hit an exact cue length end time @
plan.sections (extension).

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: How is the cue written in a plan? → A: A document statement `CUE <seconds> SECONDS` (for example
  `CUE 42.5 SECONDS`), at most once, before the first SECTION; canonical JSON `"cue_seconds": 42.5`; the formatter
  writes it after the tempo lines.
- Q: Which view is the "plan sections" of the AC? → A: `midigenesis mgl inspect PLAN` (the preview JSON): each
  section gains `start_seconds` and `end_seconds`, and a top-level `cue` object {`seconds`, `end_seconds`, `tempo_bpm`,
  `bar`} appears only when the plan has a cue. Without a cue the inspect JSON is unchanged.
- Q: Where does the fit tempo change go? → A: At beat 1 of the last section's first bar, written into the compiled
  score's tempo map only (the plan text is not rewritten).
- Q: What is "exact"? → A: Within 1 ms, because a MIDI tempo is a whole number of microseconds per quarter note; the
  tempo is rounded to the nearest whole microsecond and the residual is reported.
- Q: Does the cue ever change bar counts automatically? → A: No; the nearest fitting bar count is only suggested in the
  `mgl.cue.unreachable` message.

## Background

A composer scoring to picture or to a fixed slot (a 30-second spot, a 92.5-second cue) writes the plan's sections in
bars, but bars at a tempo rarely add up to the required time. Today the composer must work out a tempo by hand, and the
plan has no way to state the target, so nothing checks it. MG-152 gave the plan harmony intent; this addition lets the
plan state the cue length and have the compiled song end on it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - State a cue length and end on it (Priority: P1)

The composer adds one statement, the cue length in seconds, to a plan with intro 4, verse 8, chorus 8 bars at 120 BPM
(40 s nominal) and a cue of 42.5 s. The compiled song's last section ends at 42.500 s. The section listing of the plan
shows every section's start and end time with the cue line, and says which tempo change made the fit.

**Why this priority**: AC-1, the only acceptance item.

**Independent Test**: compile the fixture plan with the cue; the end of the last section, computed from the exported
song's tempo map, is within 1 ms of 42.5 s; without the cue statement the song is byte-identical to before.

**Acceptance Scenarios**:

1. **Given** the plan above with a 42.5 s cue, **When** it compiles, **Then** the last section ends within 1 ms of
   42.5 s, every bar count is unchanged and one tempo change at the start of the last section is added.
2. **Given** a cue the last section can only reach with a tempo outside 20..400 BPM or more than 15% away from the
   plan's tempo there, **When** it compiles, **Then** it is refused with `mgl.cue.unreachable`, naming the needed tempo
   and the nearest bar count of the last section that would fit within 15%.
3. **Given** a plan without the cue statement, **Then** parsing, formatting, JSON and compiled output are byte-identical
   to the output before this feature.
4. **Given** `midigenesis mgl inspect` on the plan, **Then** each section shows its start and end in seconds (3
   decimals) and a `cue` object gives the cue, the achieved end, the fit tempo and its bar.

### Edge Cases

- A cue of zero, negative or above 3600 s: refused by validation (`mgl.sem.range`).
- A plan whose last section already starts after the cue: `mgl.cue.unreachable`.
- A plan with an explicit tempo change inside the last section: the fit tempo replaces the tempo from the last
  section's start until that change; refused with `mgl.cue.unreachable` when the later change makes the fit impossible.
- MG-3759 endings (hit, fade) keep their bars; the cue counts the end of the last bar, not the fade's audible end.
- Meter changes are honoured; only tempo is changed.
- Stored projects and plans replay unchanged; a missing cue takes the old route.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A plan MUST accept one optional cue statement giving the cue length in seconds (0 < cue <= 3600, up to 3
  decimals) in text, canonical JSON and formatted output.
- **FR-002**: When the cue is set, the compiled song MUST end (end of the last section's last bar) within 1 ms of the
  cue, by one added tempo change at the first bar of the last section; bar counts, meters and every earlier tempo stay
  unchanged.
- **FR-003**: When the fit tempo is outside 20..400 BPM or differs by more than 15% from the tempo in force at the last
  section's start, compilation MUST be refused with `mgl.cue.unreachable`, naming the needed tempo and the nearest
  last-section bar count that fits within 15%.
- **FR-004**: For a plan with a cue only, `midigenesis mgl inspect` MUST show each section's start and end in seconds
  and a `cue` object with the cue, the achieved end, the fit tempo and its bar.
- **FR-005**: A plan without the cue MUST parse, format, serialise, compile and inspect byte-identically to before (old route).
- **FR-006**: The new statement MUST appear in the MGL grammar and schema documents and the diagnostic registry.
- **FR-007**: No metric value, stored score or registry row changes; nothing the CHART reads changes; offline and
  deterministic.

### Key Entities

- **Cue**: length in seconds (rational with up to 3 decimals).
- **Cue fit**: added tempo (BPM, 3 decimals), its bar, the achieved end time, the residual.

## Success Criteria *(mandatory)*

- **SC-001**: On the fixture the achieved end differs from the cue by at most 1 ms; with the cue ignored (MG-152
  behaviour) the test fails.
- **SC-002**: An unreachable cue is refused with the named code and both suggestions.
- **SC-003**: Every existing MGL parser, formatter, schema and compiler test passes unchanged.

## Assumptions

- The "plan.sections" of the AC is the section list of `midigenesis mgl inspect`.
- The 15% bound keeps the fit musically close to the composer's tempo; a larger change is the composer's choice.
- Nothing here feeds the CHART; no research ruling needed. Size about 2.5 h; no split.
