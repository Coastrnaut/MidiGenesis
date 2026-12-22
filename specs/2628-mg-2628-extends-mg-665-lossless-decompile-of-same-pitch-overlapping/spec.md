# Feature Specification: Lossless decompile of a pickup and of overflow lanes through MIDI (extends MG-665)

**Feature Branch**: `feat/r7-g047-mgl`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-2628 (R8-355, rule-8 addition to the passed MG-665). `midigenesis mgl decompile` of a project or MIDI file compiled from a plan with a PICKUP writes the pickup back as `PICKUP <length>` instead of a short first METER bar plus a filler section GAP_1. AC-1: after decompile with --overlap-lanes, compile to MIDI and re-import, every original track keeps its name and position and its note multiset (with its overflow lanes). AC-2: decompile compiled pickup plan at cli-mgl-decompile-output, test backlog.r8_355.ac02. AC-3..AC-5 are covered by existing tests."

## Clarifications

### Session 2026-12-21

- Q: Should the pickup reading be the default output of `mgl decompile`, or need a new option? → A: Default (recommended; autonomous run, lead default). It changes only pickup-shaped scores, whose old plan had shifted bars and an empty filler section; FR-008 forbids a new option.
- Q: Should the report say that a pickup was read? → A: No. No new diagnostic code (FR-008); the `PICKUP` line in the plan is the record. Reports of pickup scores lose only the `mgl.decompile.section_fill` note that the GAP filler caused.
- Q: Does the pickup reading apply to a score without sections (for example a plain MIDI file)? → A: Yes. The single filler section `ALL` then starts at bar 1 and bar 0 is the pickup; a score with sections needs its first section to start at bar 1 or later.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A decompiled pickup plan reads as a pickup again (Priority: P1)

A musician or agent compiles a plan that starts with an upbeat (`PICKUP 1/4` and pickup notes in bar 0) and later
decompiles the project or the MIDI file back into a plan with `midigenesis mgl decompile`. Today the plan comes back
with a short first meter (`METER 1/4`), an empty filler section `GAP_1` covering the upbeat, and every bar number shifted
by one, so the musician's bar 1 is the plan's bar 2 and validation flags the empty filler section. After this feature the
decompiled plan says `PICKUP 1/4`, the pickup notes sit in bar 0, the first full bar is bar 1 as in the original, and
there is no filler section for the upbeat.

**Why this priority**: It is the open acceptance AC-2 of this feature (`cli-mgl-decompile-output`), and bar numbers that
match the original are what makes a decompiled plan editable by a person.

**Independent Test**: The ctest `backlog.r8_355.ac02` compiles a planted pickup plan with pickup notes, decompiles the
project and the MIDI file with the CLI, and checks the printed plan has `PICKUP`, no `GAP_` section and no `METER` line
for the pickup, and that compiling it again gives the same note events, meters and tempos as the original.

**Acceptance Scenarios**:

1. **Given** a plan with `PICKUP 1/4`, notes in bar 0 and sections from bar 1, compiled to a project, **When** the project
   is decompiled, **Then** the plan text has a `PICKUP 1/4` line, no section named `GAP_1`, and its sections start at bar 1.
2. **Given** that decompiled plan, **When** it is compiled with the same seed, **Then** the note events (start tick,
   duration, pitch, velocity, articulation) of every track, the meter map and the tempo map equal those of the original
   compile exactly.
3. **Given** the MIDI file of the same compile, **When** it is decompiled, **Then** the plan also has `PICKUP 1/4` and
   recompiles to the same note events.
4. **Given** the planted fault "pickup reading switched off" (the decompiler behaving as the passed MG-665 did), **When**
   the test runs, **Then** it fails, because the output has a `GAP_` filler section and no `PICKUP`.

---

### User Story 2 - Overflow lanes keep track identity through MIDI export (Priority: P2)

A person decompiles a score with same-pitch overlaps using `--overlap-lanes`, compiles the plan to a MIDI file and
imports that file again. Each original track must still be there under its own name and in its own position, and its
notes together with the notes of its `_overlap` lanes must be exactly the original notes: none lost, none added.

**Why this priority**: It is the residual AC-1 of MG-665: the passed feature proved the plan roundtrip, not the route
through a MIDI file.

**Independent Test**: The overlap check `mgl.r6_decompile_overlap_lossless` gains a MIDI step: write the compiled
lane plan to MIDI, read it back, fold the lanes onto their tracks by name, and compare per-track note multisets with the
original; a planted lost note and a planted added note are each reported as a difference.

**Acceptance Scenarios**:

1. **Given** the planted overlap fixture of MG-665, **When** it is decompiled with overflow lanes, compiled, exported to
   MIDI and re-imported, **Then** the first tracks of the imported score carry the original track names in the original
   order, every other track is named `<original>_overlap...`, and each original track's folded note multiset (start,
   duration, pitch, velocity) equals the original.
2. **Given** the same comparison, **When** one note is removed from or added to the re-imported score, **Then** the
   comparison reports a difference.

### Edge Cases

- A real short first bar (a plan that writes `METER 1/8` then `METER 4/4 AT BAR 2` and puts a section in that first bar):
  a section starts at score bar 0, so it stays a METER bar as before.
- A chord in bar 0 (harmony during the upbeat): a plan section cannot carry it, so the score is decompiled as before.
- A one-bar piece, or a first bar longer than or equal to the second: no pickup reading.
- A pickup length whose rebuilt meter differs from the score's first meter (for example the score's first meter is
  written with another denominator than the one a PICKUP would produce): no pickup reading, output as before.
- A tempo change inside the pickup: it is written at bar 0 and compiles back to the same tick.
- Same-pitch overlaps inside the pickup bar: trimmed by default or moved to overflow lanes as before; lanes patch from
  bar 0 as well.
- Inputs that are not pickup-shaped (every existing fixture without a pickup): plan text and report are byte-identical.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mgl decompile` MUST read a score as having a pickup when all of these hold: the first meter starts at
  score bar 0; the next meter starts at score bar 1; bar 0 is shorter than bar 1; a `PICKUP` of bar 0's length,
  followed by the remaining meters, rebuilds exactly the score's meter map; no section starts at score bar 0; no chord
  sounds in bar 0; the piece has at least two bars.
- **FR-002**: For such a score the plan MUST write `PICKUP <length of bar 0>`, MUST NOT write a meter line for bar 0,
  MUST number plan bars as the score does (bar 0 is the pickup, bar 1 the first full bar), MUST tile sections from bar 1
  (a score without sections gets one filler section `ALL` from bar 1), and MUST write note, controller and pitch-bend
  patches that cover bar 0. No report line is added for the pickup.
- **FR-003**: Compiling the decompiled plan of a pickup score MUST give the same note events, meter map and tempo map as
  the score.
- **FR-004**: For every other score the plan text, the result fields and the report MUST be byte-identical to the
  output before this feature.
- **FR-005**: Same-pitch overlap handling MUST be unchanged: trimmed by default (MG-3764), moved to `_overlap` lanes with
  `--overlap-lanes` (MG-665), in pickup scores as in others.
- **FR-006**: The overlap check MUST prove the MIDI route: decompile with lanes, compile, export to MIDI, re-import,
  fold lanes by name and compare per-track note multisets with the original, and catch a planted lost or added note.
- **FR-007**: The ctest `backlog.r8_355.ac02` MUST run the CLI on a planted pickup plan (project and MIDI input) and MUST
  fail on the output shape the passed MG-665 gives (a `GAP_` filler and no `PICKUP`). Because the CLI has no option to
  switch the reading off (FR-008), the planted fault itself is run in the core check `mgl.r6_decompile_overlap_lossless`
  with `readPickup` off, which must produce exactly that shape.
- **FR-008**: No new diagnostic code, CLI option, exit code or MGL construct; no network or provider access; the change
  stays in the Qt-free core; output is deterministic (same input, same plan text).
- **FR-009**: AC-3, AC-4 and AC-5 of the ledger row are covered by existing tests and are named, not rebuilt:
  RR10-0007 (raw MIDI identity report), codex-wave-027:41 (per-track event multiset, warning multiplicity, names) and
  R-IDEA-30804 (MIDI export and re-import with tempo and metre maps).

### Key Entities

- **Pickup score**: a score whose bar 0 is shorter than bar 1 and meets every condition of FR-001.
- **Note event**: (start tick, duration ticks, pitch, velocity, articulation) of one note, compared as a multiset per
  original track including its overflow lanes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted pickup plan decompiles to a plan with `PICKUP` and 0 filler sections, and recompiles with 0
  differing note events, meters or tempos, from both the project and the MIDI file.
- **SC-002**: With the pickup reading switched off (core check), the output has the `GAP_` shape that
  `backlog.r8_355.ac02` rejects, so the planted fault is caught.
- **SC-003**: The MIDI-route overlap comparison finds 0 differences on the overlap fixture and reports a difference for
  each of the two planted faults (one note lost, one note added).
- **SC-004**: Every existing decompile test (`mgl.decompile`, `mgl.r6_decompile_overlap_lossless`,
  `cli.mgl_decompile_overlap`, the plan-level roundtrip and import tests) passes with no expected output changed.

## Assumptions

- The pickup reading is the default; no option is added, because it changes only scores that are pickup-shaped, whose
  old output was a misleading plan (shifted bars and an empty filler section).
- A score that matches FR-001 but came from a plan with a genuine short first bar and no section in it decompiles to
  `PICKUP`; both plans compile to the same score, so no note, meter or tempo is lost.
- Offline only: zero outbound connections, 0 USD.
