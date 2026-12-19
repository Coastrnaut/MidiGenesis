# Feature Specification: Album transition detectors (thinning, sweep, ramp)

**Feature Branch**: `feat/w1-g027-album` (spec folder `specs/1986-mg-1986-album-system-measure-part-2`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-1986 (album, system: measure, part 2: album transition detector [feature: thinning and sweep transitions];
source CAP-0418, units R-IDEA-11626:res1, R-IDEA-30114). AC-2: Each detector is a stated note-level rule recorded in the
transition design doc: thinning, fewer sounding tracks or lower onset density than the window before; sweep, a
one-direction pitch run of at least one beat; ramp, a one-direction rise in velocity or density. A detection confirms
the device is present; it is not a quality judgement.

## Clarifications

### Session 2026-12-18

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04), recorded as a lead-reviewable
decision.

- Q: Which boundaries get a transition reading? → A: Every section start after the first (the transition leads into a
  section); the song end is not a boundary (FR-001).
- Q: Does a track count as sounding in a window when a note held from earlier still sounds there? → A: Yes; sounding
  means any note overlapping the window; onsets count only notes starting inside it (FR-002).
- Q: How are beats without onsets treated by the ramp? → A: They are skipped; the ramp reads the beats of the window
  that hold onsets, in order, and needs at least three (FR-004).
- Q: Is the album view a new command? → A: No; a core reading over the album's songs in album order with canonical JSON,
  for the album measurements to call; a command can follow under its own id.

## User Scenarios & Testing *(mandatory)*

The users are the album measurements (the system) and the musician or reviewer who wants to know which transition
devices lead into each section of each album track. Songs move between sections with recognisable devices: the
texture thins before a drop, a run sweeps up into the chorus, the drums ramp up in loudness. Today nothing reports them.

### User Story 1 - Transition devices are detected by stated rules (Priority: P1)

For every section boundary of a song, the detector reports which of thinning, sweep and ramp are present in the window
leading into the boundary, each with the evidence that triggered it, by the rules written in the transition design doc.

**Why this priority**: it is AC-2.

**Independent Test**: constructed songs, one per device, each with a control that lacks the device.

**Acceptance Scenarios**:

1. **Given** a song whose last bar before a boundary has two of four tracks sounding (four in the bar before), **When**
   transitions are detected, **Then** thinning is reported for that boundary with both track counts.
2. **Given** a song whose last bar before a boundary has 4 onsets where the bar before had 16 (same tracks), **Then**
   thinning is reported with both onset counts.
3. **Given** a rising eighth-note run of five notes (two beats) before a boundary, **Then** sweep is reported (direction
   up, length in notes and beats); a run of two notes (less than one beat) is not.
4. **Given** velocities rising beat by beat over the last bar (60, 70, 80, 90), **Then** ramp is reported (kind
   velocity); onsets per beat rising (1, 2, 3, 4) give ramp (kind density); a flat bar gives none.
5. **Given** the control songs without the devices, **Then** no detection is reported.

### User Story 2 - Album view (Priority: P2)

For an album (a list of songs in album order), the detections are listed per track and boundary, so the album's
transitions can be compared.

**Acceptance Scenarios**:

1. **Given** two songs, **When** the album detections are read, **Then** each song's boundaries and devices appear
   under its track id, in album order, and the report states that a detection is not a quality judgement.

### Edge Cases

- A boundary whose section before it is shorter than two bars: thinning compares the last bar with the bar before even
  when that bar belongs to the previous section; at the song's first bar there is no window before, so thinning is not
  evaluated (`not_evaluated`, reason `no_window_before`).
- Percussion tracks count for thinning and ramp (sounding tracks, onsets, velocity) but never for sweep (no pitch line).
- Chords: a sweep is read on the top line of each pitched track (highest pitch per onset).
- A song without sections has no boundaries.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Boundaries are the section starts after the first. The window of a boundary MUST be the last bar before
  it; the window before is the bar before that.
- **FR-002**: Thinning MUST be detected when the window has fewer sounding tracks (tracks with at least one note
  sounding inside it) or fewer onsets than the window before.
- **FR-003**: Sweep MUST be detected when the top line of a pitched track has, inside the window, a run of at least
  three consecutive onsets whose pitches all rise or all fall (each step non-zero), lasting at least one beat from the
  first onset to the last onset.
- **FR-004**: Ramp MUST be detected when, over the window's beats that hold onsets (at least three), either the mean
  velocity per beat or the onset count per beat never falls from beat to beat and the last beat is higher than the first.
- **FR-005**: Each detection MUST carry its evidence (counts, direction, run length, per-beat values) and the report MUST
  state the device is present, not that the transition is good.
- **FR-006**: The rules MUST be recorded in the transition design doc (this feature's contract,
  `contracts/transition-detectors.md`) with their thresholds, and the code MUST follow that text.
- **FR-007**: Detection MUST be Qt-free, deterministic and offline, with canonical JSON (schema `mg.transitions/1`)
  for a song and for an album (`mg.album_transitions/1`).

### Key Entities

- **Boundary transitions**: boundary index, bar, sections before and after, the three device results.
- **Device result**: device, present (bool), evaluated (bool), reason, evidence.

## Success Criteria *(mandatory)*

- **SC-001**: Each of the three devices is detected on its planted song and not on its control (6 of 6 cases).
- **SC-002**: The rules in the design doc and the thresholds in the report agree (window 1 bar, sweep at least 3 onsets
  and 1 beat, ramp at least 3 beats).
- **SC-003**: The same song read twice gives byte-identical JSON.

## Assumptions

- "Density" means onsets per bar for thinning and onsets per beat for ramp.
- The transition design doc is the contract file of this feature (the repository keeps its docs folder small).
