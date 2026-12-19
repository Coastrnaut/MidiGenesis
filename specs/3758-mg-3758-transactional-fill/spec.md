# Feature Specification: transactional fill into the next section

**Feature Branch**: `feat/mg-3756-3761-mgl-arrange`
**Created**: 2026-12-19
**Status**: Draft
**Input**: ledger MG-3758 (owner decision 306, Music suggestion batch 4, MS-28; predecessor MG-3714). Music's
song-writing test drive of build-proto-f720663c14, finding S4 (WRITING-FINDINGS.md in MidiGenesis-tmp).

## Background

Music tried three ways to put a drum fill into the bar before a chorus. `rhythm.fill` and `arrangement_transition`
only preview notes; `rhythm.apply` with `tr_drum_fill` over a bar range changed the track's engine for the whole track.
MG-1492 added `fill_before` to the MCP tool as a temporary candidate for exactly one bar. A writer working on a song
file still has no single edit that writes a fill of one or more bars before a named section, keeps the groove around
it, refuses on a lock and can be undone exactly.

## Clarifications

### Session 2026-12-19 (autonomous defaults, recorded as reversible lead decisions)

- Q: Where does the edit live? → A: in the core as one MGL patch transaction (the existing all-or-nothing transaction
  with an exact undo snapshot), and on the command line as `midigenesis mgl fill`, which writes the changed plan and
  project as `mgl patch` does. The MCP `rhythm.apply fill_before` stays as it is.
- Q: What is a "locked bar"? → A: a fill window that holds a locked note of the track, lies in a locked section, or
  belongs to a locked track. Each refuses the whole fill and changes nothing.
- Q: How many bars? → A: `--bars N`, 1..4, default 1, and never more than the bars of the section before the named one.
- Q: Which strategy writes the fill? → A: `tr_drum_fill` by default; `--strategy` may name another registered drum or
  percussion strategy. The track keeps its own engine afterwards.
- Q: Does it add a crash on the next downbeat? → A: no, not in this feature; the ledger acceptance does not ask for it.
- Q: Does `--dry-run` refuse what the real run refuses? → A: yes; it builds and applies the fill to a copy, gives the same
  refusal codes and writes nothing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Write a fill before the chorus (Priority: P1)

A writer has a compiled song with an 8-bar VERSE followed by CHORUS and asks for a 1-bar drum fill before CHORUS. Bar 8
of the verse is the fill; bars 1-7 keep every drum note as it was, and the track keeps its engine.

**Independent Test**: build the fill transaction on a planted 8-bar section, apply it and compare the drum notes of
bars 1-7 before and after.

**Acceptance Scenarios**:

1. **Given** a planted project whose VERSE (bars 1-8) precedes CHORUS, **When** a 1-bar fill before CHORUS is applied,
   **Then** the drum notes starting in bars 1-7 are identical (start, length, pitch, velocity, id) and bar 8 holds the
   fill strategy's notes.
2. **Given** the same project, **When** a 2-bar fill is applied, **Then** bars 7-8 change and bars 1-6 do not.
3. **Given** the applied fill, **When** the plan is read, **Then** the drum track's ENGINE is the one it had before.
4. **Given** the command line, **When** `mgl fill PLAN PROJECT --track DRUMS --before CHORUS --seed 3 --out-plan P
   --out-project Q` runs, **Then** it writes both files and prints a receipt with the before and after revisions.

### User Story 2 - A lock refuses the fill (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a locked drum note in bar 8, **When** the fill is asked for, **Then** it is refused with
   `mgl.fill.locked`, naming the bar, and the project is unchanged.
2. **Given** a locked drum track or a locked section over the window, **When** the fill is asked for, **Then** it is
   refused and the project is unchanged.

### User Story 3 - Undo restores the exact old revision (Priority: P1)

**Acceptance Scenarios**:

1. **Given** an applied fill, **When** it is undone, **Then** the project's revision equals the revision before the
   fill, byte for byte.

### Edge Cases

- `--before` names the first section: refused (`mgl.fill.no_bar_before`).
- `--before` names no section: refused (`mgl.fill.unknown_section`).
- `--bars` is 0, more than 4 or longer than the section before: refused (`mgl.fill.bars`).
- The track does not play in a bar of the window: the transaction's own refusal (`mgl.tx.inactive_section`).
- A section override that picks another engine in the window: refused, since the fill would not be what it says.
- `--dry-run` previews the receipt and writes nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The core MUST build, from a project, a track name, a section name, a bar count (1..4), a seed and a
  strategy, one patch transaction that sets the fill strategy, regenerates exactly the window bars and sets the
  track's own engine back.
- **FR-002**: The window MUST be the last N bars before the named section.
- **FR-003**: Notes of the track that start outside the window MUST stay identical (ids included).
- **FR-004**: A locked note of the track in the window, a locked track or a locked section overlapping the window MUST
  refuse the fill (`mgl.fill.locked` for the note; the transaction's lock codes for the others) and leave the project
  unchanged.
- **FR-005**: The applied receipt MUST hold an undo snapshot; undoing MUST restore the exact revision before the fill.
- **FR-006**: `midigenesis mgl fill PLAN PROJECT.mgproj --track T --before SECTION --seed N [--bars N] [--strategy S]
  (--dry-run | --out-plan FILE --out-project FILE.mgproj)` MUST apply the fill and print a JSON receipt with
  `beforeRevision`, `afterRevision`, the window bars and note counts; refusals print the code and exit 5.
- **FR-007**: The fill MUST NOT change the track's engine, any other track, the harmony or the sections.

### Key Entities

- **Fill request**: track, section, bars, seed, strategy.
- **Fill window**: first and last MGL bar of the fill.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted 8-bar case, 100 percent of the drum notes of bars 1-7 are unchanged after the fill.
- **SC-002**: Every lock case of the planted project is refused, and the revision after the refusal equals the one
  before.
- **SC-003**: Undo gives the before revision in 1 of 1 planted cases.

## Assumptions

- The project is a compiled MGL plan plus its composition, as `mgl patch` uses.
- Planted fixtures only.
