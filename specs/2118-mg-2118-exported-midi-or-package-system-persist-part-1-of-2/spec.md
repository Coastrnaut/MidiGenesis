# Feature Specification: Exports keep what they drop today, part 1 of 2 (MG-2118)

**Feature Branch**: `feat/spec-ahead-9`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2118 (CAP-0501, actor system, artifact exported MIDI or package), five acceptance criteria:

- AC-1: each drop in the named list of MIDI export drops is kept in the export. Test
  `backlog.cap_0501.ac01_fix_remaining_midi_export_drop`.
- AC-2: dynamics and expression text are present in the MusicXML export. Test `backlog.cap_0501.ac02_keep_dynamics_musicxml_export`.
- AC-3: editable swell breakpoints, sustain and note order survive an SMF round trip. Test
  `backlog.cap_0501.ac03_keep_editable_swell_breakpoint_throu`.
- AC-4: an imported CC curve exports unchanged, and untouched points are kept. Test
  `backlog.cap_0501.ac04_keep_imported_cc_curve_export`.
- AC-5: applying a template keeps a bridge's tempo change relative to its start. Test
  `backlog.cap_0501.ac05_keep_relative_tempo_change_when_appl`.

Context found in the code (2026-12-22):

- The MIDI writer reports three kinds of change today:
  - same-pitch overlaps, which are fixed;
  - key modes, which are changed, with the exact key kept in a text event;
  - tuning gaps: notes of a tuned song that found no free channel for their pitch bend. Tuning gaps are left out of the export
    report altogether.
- The score export writes velocity dynamics (MG-1266), but it drops controller events as a whole (one `controllers` item per track).
- Expression lanes (MG-424) replace only the edited span.
- Template adaptation already carries tempo changes with their sections (MG-1585).

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous spec-ahead run, no owner question).

- Q: How is a tuned note kept when no channel is free for its bend? → A: with a MIDI Tuning Standard real-time single-note
  tuning change (universal real-time SysEx) for that key before the note, restored after it; the file says so in the export
  report as `tuning_gap` with disposition `changed` ("tuned by key, not by bend").
- Q: What counts as a swell for a hairpin? → A: a run of controller 11 or 7 values that keeps one direction and changes by at
  least 16 over at least one beat.
- Q: Which tempo changes become words? → A: two or more successive tempo points that all fall ("rit.") or all rise ("accel."),
  written at the first of them.
- Q: Do scores and MIDI files of existing songs change? → A: only songs that have controller swells, sustain or tempo runs (the
  score gains marks) or tuning gaps (the MIDI gains tuning messages); every other song exports byte-identically. These are
  intended changes, and the plan names every committed golden that holds such a song.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Tuned notes keep their tuning (Priority: P2)

A tuned song with more tuned voices than free MIDI channels exports every note with its tuning, and nothing is left silent in
the report.

**Independent Test**: a tuned song with more simultaneous distinct bends than free channels; every note sounds at its tuned pitch
in the written file.

**Acceptance Scenarios**:

1. **Given** a tuned song whose notes need more bend channels than are free, **When** exported to MIDI, **Then** every note's tuning
   is in the file and the export report has no `dropped` MIDI item (the kept notes are listed as `changed`).
2. **Given** a song with no tuning, **When** exported, **Then** the file is byte-identical to today.

### User Story 2 - The score shows the dynamics (Priority: P2)

The exported score carries the swells and pedalling of a part as hairpins, pedal marks and expression words, instead of only
listing the controller events as dropped.

**Independent Test**: a part with an expression swell, a sustain pedal and a ritardando; the score has a crescendo hairpin, pedal
marks and "rit."; the `controllers` drop item shrinks to what is still not written.

**Acceptance Scenarios**:

1. **Given** a rising expression swell over a section, **When** exported to MusicXML, **Then** a crescendo hairpin spans it.
2. **Given** sustain pedal events, **When** exported, **Then** pedal start and stop marks are written at those positions.
3. **Given** a slowing tempo over the last bars, **When** exported, **Then** "rit." is written where the slowing starts.
4. **Given** a song without controllers or tempo changes, **When** exported, **Then** the score is byte-identical to today.

### User Story 3 - Controller curves survive the file (Priority: P1)

Swell breakpoints, sustain and the order of notes come back unchanged after writing a song to MIDI and reading it again; an
imported controller curve is written back exactly, and points nobody edited stay as they were.

**Independent Test**: export, re-import and compare controller events and note order; import a file with a dense CC curve,
edit one span, export, and compare the untouched points.

**Acceptance Scenarios**:

1. **Given** a track with a swell, sustain and notes that start together, **When** written and read back, **Then** every controller
   point (tick, controller, value) and the note order are equal.
2. **Given** an imported file with a dense CC 1 curve, **When** exported without edits, **Then** every point is written unchanged.
3. **Given** the same curve with one span edited, **When** exported, **Then** every point outside the span is unchanged.

### User Story 4 - The bridge keeps its tempo change (Priority: P3)

When a template is applied to a song whose bridge slows in its third bar, the adapted song's bridge also slows in its third bar,
wherever the bridge now starts.

**Independent Test**: adapt a song with a bridge tempo change at bar 3 of the bridge to a template that moves the bridge; the
change is at bar 3 of the new bridge.

**Acceptance Scenarios**:

1. **Given** a bridge with a tempo change two bars after its start, **When** a template places it elsewhere, **Then** the change is
   two bars after the new start.

### Edge Cases

- Two overlapping notes of the same key on one channel needing different tunings: key tuning cannot hold both, so the later note keeps
  today's route and is counted in a `tuning_gap` item with disposition `dropped` (never silent).
- A swell that rises and falls inside one bar: one hairpin per direction run, the shortest written run one beat.
- Sustain events on a drum track: not written as pedal marks.
- A controller curve with two points at the same tick: both kept in their order.
- A bridge shorter than the offset of its tempo change after adaptation: the change is left out and noted, as MG-1585 does today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The "named list" of MIDI export drops MUST be the list in this spec: notes of a tuned song that find no free channel
  for their bend (tuning gaps). Each MUST be kept in the file by key tuning and listed as `tuning_gap` / `changed`; a note that still
  cannot be kept (the tuning record cannot be read, or a same-key overlap on one channel needs a second tuning) MUST be listed as
  `tuning_gap` / `dropped`.
- **FR-002**: The score export MUST write expression-controller swells (controller 11 and 7) as crescendo or diminuendo hairpins,
  sustain (controller 64) as pedal marks, and a slowing or quickening tempo as "rit." or "accel."; what it still cannot write stays in
  the `controllers` item, counted.
- **FR-003**: Writing a song to MIDI and reading it back MUST keep every controller event (tick, type, number, value, order at a tick)
  and the note order.
- **FR-004**: An imported controller curve MUST be written back with every point unchanged; an edit MUST change only points inside its
  span.
- **FR-005**: Template adaptation MUST keep each tempo change at the same offset from its section's start.
- **FR-006**: Songs without tuning, controllers or tempo changes MUST export byte-identically; stored projects replay unchanged.
- **FR-007**: No test MUST call a provider or spend.

### Key Entities

- **Tuning gap**: a tuned note with no channel for its bend.
- **Score dynamics mark**: hairpin, pedal mark or tempo word, with its start and end.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the tuning fixture, 0 notes lose their tuning (each sounds within 1 cent of its tuned pitch) and 0 MIDI items
  are `dropped`.
- **SC-002**: In the dynamics fixture, 1 hairpin, 2 pedal marks and 1 "rit." are present; songs without controllers export
  byte-identically.
- **SC-003**: After a round trip, 100% of controller points and the note order are equal.
- **SC-004**: After a one-span edit, 100% of points outside the span are unchanged.
- **SC-005**: The bridge tempo change is at the same bar offset after adaptation.

## Assumptions

- The size (about 7 h in total) calls for splits; see the plan.
- AC-5 is already met by MG-1585; this item adds its named test.
- AC-3 and AC-4 may already hold in part; their tests come first and any gap they find is fixed in the same part.
