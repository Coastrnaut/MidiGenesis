# Feature Specification: Tuned notes keep their tuning when no bend channel is free (MG-3916)

**Feature Branch**: `feat/r7-g093-export`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-3916, part a of MG-2118 (CAP-0501 AC-1, actor system, artifact exported MIDI or package). The parent spec is
`specs/2118-mg-2118-exported-midi-or-package-system-persist-part-1-of-2` (plan section a); MG-3917..3919 keep AC-2..AC-5.

- AC-1: each drop in the named list of MIDI export drops is kept in the export. Test
  `backlog.cap_0501.ac01_fix_remaining_midi_export_drop`.

Context found in the code (2026-12-22): a tuned song gives each note its tuning by pitch bend on a channel of its own. A note that
finds no free channel plays on its part's channel with whatever bend that channel has, so it sounds out of tune, and the export
report does not list it (tuning gaps are counted, but left out of the report).

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (from the parent spec; autonomous run, no owner question).

- Q: How is a tuned note kept when no channel is free for its bend? → A: with a MIDI Tuning Standard real-time single-note tuning
  change for that key before the note, restored after it; the report lists it as `tuning_gap` / `changed` ("tuned by key, not by
  bend").
- Q: Which list is "the named list" of MIDI export drops? → A: the tuning gaps; the other MIDI rewrites (same-pitch overlaps, key
  modes) are already kept or reported.
- Q: Which tuning program do the key tuning messages change? → A: program 0, selected once on that channel at the start of the
  part's track (tuning program select = 0), so a synth that honours the standard applies them.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Tuned notes keep their tuning (Priority: P1)

A musician exports a tuned song with more tuned voices than free MIDI channels. Every note sounds at its tuned pitch in the file, and
the report says how each one was kept.

**Why this priority**: the notes are audibly out of tune today, without a word in the report.

**Independent Test**: export a tuned song with more simultaneous distinct bends than free channels, read the file back, and check
every note's sounding pitch and the report.

**Acceptance Scenarios**:

1. **Given** a tuned song whose notes need more bend channels than are free, **When** it is exported to MIDI, **Then** every note
   sounds within 1 cent of its tuned pitch, and the report lists the key-tuned notes as `tuning_gap` / `changed`.
2. **Given** a song with no tuning, **When** it is exported, **Then** the file is byte-identical to today.
3. **Given** a song whose tuning record cannot be read, **When** it is exported, **Then** the report lists one `tuning_gap` /
   `dropped` item for the song.

### Edge Cases

- Two overlapping notes of the same key on one channel needing different tunings: key tuning cannot hold both, so the later note
  keeps today's route and is counted in a `tuning_gap` / `dropped` item (never silent).
- On every channel of the part the bend changes during the note: the note keeps today's route and is counted as not kept.
- A key-tuned note's key returns to its equal-tempered value after the note ends, so later notes of that key are not affected.
- Drum parts are never tuned (unchanged).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each note of a tuned song that finds no free channel for its bend MUST be kept by a key tuning message before the
  note and a restoring message after it, on a channel of its part whose bend does not change during the note. The key tuning
  MUST allow for that channel's bend at the note's start, so the note sounds at its tuned pitch (its key plus the tuning's shift
  for that pitch class).
- **FR-002**: The export report MUST list, per part, the key-tuned notes as `tuning_gap` / `changed` with "<n> notes tuned by key,
  not by bend".
- **FR-003**: A note that still cannot be kept (on every channel of its part, another note of the same key overlaps it or the
  bend changes during it) MUST be listed as
  `tuning_gap` / `dropped`, with its count; an unreadable tuning record MUST give one `tuning_gap` / `dropped` item for the song.
- **FR-004**: Songs without a tuning record MUST export byte-identically; stored projects replay unchanged; tuned songs whose notes
  all find a channel keep their bytes.
- **FR-005**: The test is offline: no provider call and no spend.

### Key Entities

- **Tuning gap**: a tuned note with no channel for its bend; now kept by key tuning, or counted when it cannot be.
- **Export report item**: target, kind `tuning_gap`, disposition, track, detail.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the tuning fixture, 0 notes lose their tuning (each sounds within 1 cent of its key plus the tuning's shift) and 0 MIDI report items are `dropped`.
- **SC-002**: The same-key overlap case gives exactly one `dropped` item with count 1.
- **SC-003**: A song without tuning exports byte-identically (hash recorded in the test).
- **SC-004**: The planted report built as if no note were key-tuned shows `dropped` and is refused (planted fault `still-dropped`).

## Assumptions

- Synths that ignore the tuning message play the note as today; the report still says it was key-tuned. This is a documented
  limit of the standard, not a silent loss.
- No committed MIDI golden holds a tuned song with more voices than channels (re-checked in tasks T001).
- MG-3917 (score dynamics) shares the export report file in another function and runs after this part.
