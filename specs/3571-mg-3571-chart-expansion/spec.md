# Feature Specification: MG Chart expansion to one editable score

**Feature Branch**: `feat/mg-3570-3574-chart-parity`

**Created**: 2026-12-14

**Status**: Draft

**Input**: User description: "MG-3571 MG Chart expansion to one editable score. Expand a read MG Chart (MG-3570) into the notes, controllers, bends, tempo, metre and markers the pipeline builder of its dialect writes, with versioned timing rules (mgchart-timing/1): header, section and pattern SWING, swing= and late=, triplet units and compound metres left unswung, repeats, loudness letters, occurrence options, derived lanes and LAYER, mutes, tempo ramps, bend and vibrato gestures. Looseness and loudness spread reproduce the builder exactly, including its seeding and draw order. Write the builder's MIDI bytes and convert the same expansion to the one editable score that MGL also feeds. Shared patterns are cloned only at an edited placement. No AI call; never reads a reference MIDI."

## Context

MG-3570 reads MG Chart text. This feature turns the reading into music exactly as the album pipeline's builder of
the same dialect did: every note at the same tick with the same length and loudness, every controller and bend, the
same tempo, metre and section markers, and the same build remarks. The builders add small timing looseness and
loudness spread from a random generator seeded by the song's `SEED`; MidiGenesis draws the same numbers in the same
order. The result is written two ways: as the builder's Standard MIDI file (so MG-3572 can compare it with the
delivered file) and as the one editable score that MGL also produces, so one validator and the Studio (MG-3573) serve
both formats. The rules are named `mgchart-timing/1`; a later change to them gets a new name and leaves old songs
rebuilding as before.

## Clarifications

### Session 2026-12-14

- Q: Which build date goes into the funk credit text? → A: 2026-12-13 by default (the day the funk corpus was built), changeable by the caller; the industrial credit is fixed by its builder (recommended: the delivered files carry that date).
- Q: Where are the delivered files' hashes for the two fixtures kept? → A: In `tests/fixtures/chart/expected.tsv` beside the fixtures (fixture, dialect, delivered MIDI SHA-256), committed; the delivered files themselves stay outside the repository.
- Q: In which time unit does the editable score hold the rebuilt notes? → A: Whole ticks at 480 per quarter, exactly the starts and lengths of the written file after the same-pitch trim, so the score and the file agree note for note.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Rebuild a delivered song exactly (Priority: P1)

A maintainer expands the read industrial 035 and funk 002 charts and writes their MIDI files. Each file is byte for
byte the delivered file of that song.

**Why this priority**: Proof A (400-song parity) rests on it.

**Independent Test**: expand the two committed fixtures, write the MIDI bytes and compare their SHA-256 with the
hashes of the delivered files recorded in `tests/fixtures/chart/expected.tsv`.

**Acceptance Scenarios**:

1. **Given** the industrial 035 fixture, **When** it is expanded and written, **Then** the bytes hash to the
   delivered file's SHA-256 recorded for it.
2. **Given** the funk 002 fixture with the build date 2026-12-13, **When** it is expanded and written, **Then** the
   bytes hash to the delivered file's recorded SHA-256.
3. **Given** a chart with `SEED 7` and one with `SEED 8` but the same music, **When** both are expanded, **Then** the
   notes of lanes with looseness differ and the lanes without looseness and spread do not.

---

### User Story 2 - The timing rules are explicit (Priority: P1)

A maintainer reads which timing rules a rebuild used and can rely on them: swing from the pattern, else the section,
else the header; patterns with triplet units (unit not 0.5, 1 or 2) and compound metres (eighth-note metres whose
count is a multiple of 3) stay straight; `late=` shifts by percent of a sixteenth.

**Why this priority**: the funk corpus depends on swing; a silent change would break parity.

**Independent Test**: expand small funk charts with swing set at each level and check the note ticks.

**Acceptance Scenarios**:

1. **Given** a funk pattern of sixteenths with header `SWING 58`, **When** expanded, **Then** the second sixteenth of
   each eighth starts 0.16 sixteenths late (before looseness).
2. **Given** the same pattern with `unit=4/3` or `metre=6/8`, **When** expanded, **Then** it stays straight.
3. **Given** any expansion, **When** its rules version is asked, **Then** it is `mgchart-timing/1`.

---

### User Story 3 - One editable score with occurrence-local identities (Priority: P2)

A maintainer converts the expansion to the editable score: one track per lane in lane order (empty lanes kept), notes
after the writer's overlap trim, controllers and bends, tempo and metre maps and section markers. Every note names
the written event and the occurrence it came from, so an edit at one placement can clone only that placement.

**Why this priority**: the Studio project (MG-3573) edits this score.

**Independent Test**: convert the 035 expansion and check the track count, the note count against the written file,
and that every note from a pattern carries `chart:<event id>@<occurrence id>`.

**Acceptance Scenarios**:

1. **Given** the 035 expansion, **When** converted, **Then** the score has 26 tracks named as the lanes, and as many
   notes as the written file has note-on messages.
2. **Given** a pattern used in two sections, **When** converted, **Then** its notes in the two sections carry the same
   event IDs with two different occurrence IDs.

### Edge Cases

- A KIT pattern containing a pitch that is no drum (written in an `N` line): the builder stops with an error; the
  expansion refuses with `chart.expand.unknown_drum_pitch` and writes nothing.
- A chart without any note: nothing is written (the builder's "NOTHING WRITTEN").
- Notes pushed outside 0..127 by `up=` or derived lanes: left out, as the builder does.
- Same pitch overlapping itself on a lane: the earlier note ends 4 ticks before the next start; notes shorter than 5
  ticks are dropped.
- Tempo ramps (`TEMPO 3-4 148 > 74`): one tempo change every eighth, the last one tick early.
- Build remarks (lane already playing without `over`, pattern bar size against section metre, bars without notes,
  unused patterns, LAYER naming a missing section) appended in the builder's order and wording.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The expansion MUST place every pattern occurrence as the builder of the chart's dialect does: bar
  mapping with `from=` and `once`, `loop` across the occurrence's bars, step ranges, `skip=`, `over` replacing earlier
  notes of the covered lanes, `up=`, `vel=`, `fade=a>b` and the anvil layers (industrial).
- **FR-002**: Swing (funk only) MUST follow the order pattern `swing=`, section `SWING`, header `SWING`; patterns with
  a unit other than 0.5, 1 or 2, or an eighth-note metre whose count is a multiple of 3, MUST stay straight; `late=`
  MUST shift by that percent of a sixteenth.
- **FR-003**: Derived lanes (section lines with `from`) and `LAYER` lines MUST be applied after the section's
  occurrences, a whole-song layer skipping sections where its lane has its own music; mutes MUST be applied after
  them, shortening notes that ring into a mute unless `ring` is named.
- **FR-004**: Timing looseness and loudness spread MUST use the builder's generator seeded with the chart's `SEED`
  and draw in the builder's order (one timing draw per note group, then one loudness draw per pitch), with the same
  per-lane looseness and spread.
- **FR-005**: Bend gestures (`BEND`, `DIP`, slide `/`, fall `\`) MUST be resolved after all notes are placed, by the
  builder's rules for note starts and overlapping gestures; vibrato `~` (CC1), `SWELL` and `CC` (controllers) and
  `PUMP` (CC11) MUST be written as the builder writes them.
- **FR-006**: Tempo changes, ramps, metre changes and section markers MUST be written at the builder's ticks and in
  its order; the end of every track MUST be 1920 ticks after the last section.
- **FR-007**: The written Standard MIDI file MUST equal the builder's bytes: format 1, 480 ticks per quarter, the
  conductor track (title, credit, tempo, metre, markers) and one track per lane in lane order, empty lanes included,
  with no program, volume or pan messages.
- **FR-008**: The expansion MUST also convert to the one editable score MidiGenesis uses for MGL, with one track per
  lane, so the same validator and Studio serve both formats; every note from a pattern MUST carry its written event ID
  and occurrence ID.
- **FR-009**: Editing must not change other placements: identities are occurrence-local, so a shared pattern is cloned
  only where a placement is edited (the clone itself is made by MG-3573).
- **FR-010**: The timing rules MUST be named `mgchart-timing/1`, and a rebuild MUST report that name.
- **FR-011**: Build remarks MUST be appended to the chart's diagnostics in the builder's order and wording.
- **FR-012**: The expansion MUST be pure and Qt-free: no AI, provider, network or file access; it never reads a
  reference MIDI.
- **FR-013**: The funk credit MUST use the build date 2026-12-13 unless the caller gives another; the score MUST hold
  whole ticks equal to the written file's note starts and lengths after the same-pitch trim.

### Key Entities

- **Built song**: title, credit, meta events (tempo, metre, markers), lanes, end tick, section table, written flag.
- **Built lane**: lane (code, track name, channel, looseness, spread), notes (start, length, pitch, loudness, event
  ID, occurrence ID), controller and bend events in the builder's order.
- **Timing rules**: the named version `mgchart-timing/1`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The two committed fixtures rebuild byte for byte to their delivered MIDI files (2 of 2).
- **SC-002**: Across the 400-song corpus (MG-3574), every song whose delivered file the builder made from its
  effective source rebuilds with an equal canonical hash (target 400 of 400; each other result is reported with its
  first difference).
- **SC-003**: The editable score of a rebuilt song has exactly as many notes as the written file has note-on messages
  (100%).
- **SC-004**: Zero AI, provider, network or MIDI-file reads during expansion.

## Assumptions

- The reference builders are the pipeline's current copies, which rebuilt all 400 delivered files byte for byte on
  2026-12-13 (MG-3570 research R1); so one rules version covers the corpus.
- The generator is CPython's `random.Random` (Mersenne Twister) with its integer seeding; MidiGenesis already has an
  exact port of it.
- Sound settings (`SOUND`, preview programs) never reach the MIDI file and are not expanded.
- Tests are written and compiled now and run only in the one full run (BUILD-1000 rules).
