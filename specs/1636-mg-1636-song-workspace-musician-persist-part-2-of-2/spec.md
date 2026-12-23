# Feature Specification: Overdub against the click with latency compensation, overdub or replace as one undo step

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1636 (ledger AC-1, source CAP-0229, owner-start): "Overdubbing against the click compensates for latency
so timing is kept, and choosing overdub or replace is one undo step." Test
`backlog.cap_0229.ac01_overdub_latency_compensated`. Fail: overdub notes land late by the latency, or need several undos.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: Where does the replace span end: at the last recorded note or where recording stopped? → A: Where recording
  stopped (the take's stop tick), so silence at the end of a take replaces too; it starts at the take's start tick.
- Q: Is the offset applied before or after the count-in drop rule? → A: After. The drop rule still reads the raw arrival
  time (MG-1573 unchanged); the offset is subtracted when the take is placed on the song, clamped at the take origin.
- Q: Is the recording offset saved in the song or project? → A: No. It is a recording setting passed to placement;
  the studio keeps it in its own settings (GUI split). Songs and projects gain no field.
- Q: Does a replace remove notes of other tracks or locked regions outside the track? → A: No. Only unlocked notes of
  the armed track whose start lies in the span; any locked note starting in the span refuses the whole keep.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Overdub notes land on the beat the musician played to (Priority: P1)

A musician records a second part into a track that already has notes, playing along with the click. The click reaches
their ears a little late, and their key presses reach the studio a little late, so without help every recorded note
lands late by that delay. The studio subtracts a stated recording offset from every recorded note, so notes played on
the click land on the beat.

**Why this priority**: this is the core of the acceptance; a late overdub is the named failure.

**Independent Test**: plant a take whose notes are stamped exactly the offset after each click; with the offset set,
every note starts on its beat (within one tick); with the offset 0, they start late by the offset.

**Acceptance Scenarios**:

1. **Given** a song at 120 BPM with existing notes on the armed track and a recording offset of 40 ms, **When** the
   musician plays four notes that arrive 40 ms after each click, **Then** the four kept notes start on the four beats
   and every existing note is unchanged.
2. **Given** the recording offset is 0 (the default), **When** the same take is kept, **Then** the notes are placed
   exactly as recording did before this feature.
3. **Given** a note that arrives earlier than the offset after the take origin, **When** the take is kept, **Then**
   that note starts at the take origin (never before it).

---

### User Story 2 - Choosing overdub or replace is one undo step (Priority: P1)

The musician chooses whether the take is added beside the existing notes (overdub) or replaces the existing notes of
that track inside the take's time span (replace). Either way, keeping the take is one change: one undo puts the track
back exactly as it was.

**Why this priority**: the acceptance names "several undos" as a failure.

**Independent Test**: keep a replace take, check the song changed by exactly one step (one new workspace version, one
undo entry), and that undoing it restores the track byte for byte.

**Acceptance Scenarios**:

1. **Given** a track with notes inside and outside bar 2, **When** a replace take recorded over bar 2 is kept, **Then**
   the notes that start inside bar 2 are removed, the take is added, the notes outside bar 2 are unchanged, and the
   change is one step.
2. **Given** the same track, **When** an overdub take is kept, **Then** every existing note stays and the take is
   added in one step.
3. **Given** a kept take of either kind, **When** the musician undoes once, **Then** the track equals its state before
   the take.
4. **Given** the track is locked, or a locked note lies in the replace span, **When** the take is kept, **Then** it is
   refused with a locked message and the song is unchanged.

### Edge Cases

- Offset outside 0..500 ms: refused with a clear message; nothing is recorded with a clamped value silently.
- An empty take: refused as today ("Nothing was recorded"); no step is made.
- Replace with a take span that contains no existing notes: behaves as overdub but is still one step.
- A note that started before the span and sounds into it is kept in replace (only notes that start in the span are
  replaced) and the count of replaced notes is reported.
- Count-in on: the offset applies to notes after the count-in exactly as without it.
- Stored songs and projects: nothing about them changes; a project saved before this feature opens and plays the same.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Recording MUST accept a recording offset in whole milliseconds, 0..500, default 0.
- **FR-002**: When a take is placed on the song, every note's start and end MUST be moved earlier by the offset, never
  before the take origin (the count-in drop rule still reads the raw arrival time), and the note's length MUST stay at least one tick.
- **FR-003**: With offset 0 the placed notes MUST be identical to the notes recording placed before this feature.
- **FR-004**: Keeping a take MUST take a mode: overdub (add) or replace (remove the unlocked notes of the armed track
  that start inside the take's span, then add the take). Overdub is the default.
- **FR-005**: Keeping a take in either mode MUST be one change to the song: one workspace version when the song is in a
  workspace, one undo entry otherwise; a single undo MUST restore the track exactly.
- **FR-006**: A replace that would remove a locked note, a keep into a locked track, or a keep that changes material
  inside a region lock MUST be refused with the locked refusal (`edit.locked`) and leave the song unchanged. This holds
  for both song kinds: workspace songs and classic `.mgproj` songs (whose other hand edits skip region locks until
  MG-3928); the check is made on the take itself, not only by the workspace commit.
- **FR-007**: The kept result MUST report how many notes were added and, for replace, how many were removed.
- **FR-008**: An offset outside 0..500 MUST be refused with code `record.offset_range`; it is never clamped silently.
- **FR-009**: Recording MUST make no network or provider call (unchanged).

### Key Entities

- **Recording offset**: a whole number of milliseconds (0..500) subtracted from every captured note before placement.
- **Take mode**: overdub or replace.
- **Take span**: from the take's start tick to the tick where recording stopped.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted take, 4 of 4 notes start within 1 tick of their beat with the offset set; with offset 0,
  4 of 4 start late by the offset (within 1 tick).
- **SC-002**: Keeping a take in either mode makes exactly 1 change, and 1 undo restores the track byte for byte.
- **SC-003**: 0 existing notes outside the replace span change; 0 notes change in overdub.
- **SC-004**: A take kept with offset 0 in overdub mode equals the take kept before this feature, note for note.

## Assumptions

- The offset is stated by the musician (or later measured by a GUI tool); the existing measured input-handling
  latency is not the same quantity (notes already use the driver's time stamp) and is not used as the offset.
- The GUI control for the offset and the mode, and the undo-entry count through the studio window, belong to a GUI
  split (MG-1636-gui) in the studio window slot.
- Stored projects carry no new field; the offset and mode are recording settings, not song data.
