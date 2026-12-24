# Feature Specification: MG-3335 Metadata-only changes kept apart from sounding changes

**Feature Branch**: `feat/spec-ahead-9` (spec directory `3335-mg-3335-full-review-group-draft-04b`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-3335, full-review group DRAFT-04b. It has 10 asks, all with one ledger wording: "all; smf diff splits
events/notes/maps per call but has no metadata vs sounding layering". The traces are CX007-0023, CX007-0221, CX008-0107,
CX011-0006, CX015-0046, CX015-0134, CX015-0155, CX015-0417, CX016-0039 and CX016-0082. The siblings MG-3334 (located events,
pass), MG-3337 and MG-3485 stay separate.

## Background

`studio smf diff` compares two MIDI files one way per call:
- `--what events` gives the first different event;
- `--what notes` gives lost and added notes and F1, and with `--events` each located note (MG-3334);
- `--what maps` compares the tempo and metre maps.

No call says whether two files differ only in what a score reader sees (names, texts, markers, key signature) or in what a
performer hears (notes, tempo, programs, controllers). A renamed track and a changed note both come out as "different".

## Which source ask each acceptance criterion stands for

The ledger gives all ten criteria one wording. Each stands for the source ask it cites, read as the smallest testable case:

| AC | Source ask | What it asks, in short | Covered by |
|---|---|---|---|
| AC-1 | CX007-0023 | A data-only rename with equal notes is not changed music | US1 scenario 1 |
| AC-2 | CX007-0221 | Key and metre changed in metadata while the notes stay the same; compare per layer | US1 scenario 2, US2 scenario 1 |
| AC-3 | CX008-0107 | A round trip that loses only section markers is a structure loss, not note corruption; a bank or program rewrite is a sound change | US1 scenario 3, US2 scenario 3 |
| AC-4 | CX011-0006 | What a performer hears is kept apart from what a score reader sees, with bar and beat | US3 |
| AC-5 | CX015-0046 | Changed bytes are kept apart from changed notes | US4 scenario 1 |
| AC-6 | CX015-0134 | An environment-only change (file times, a re-encoding) does not suggest a changed score | US4 scenario 2 |
| AC-7 | CX015-0155 | A hash mismatch caused by metadata is not reported as a note change | US1 scenario 1, SC-001 |
| AC-8 | CX015-0417 | A controller-only edit and a transposition give different signals | US2 scenario 2 |
| AC-9 | CX016-0039 | Re-encoded equal files compare equal by events and maps; a silent program change is shown | US2 scenario 3, US4 scenario 1 |
| AC-10 | CX016-0082 | Note, timing and program meaning are compared separately when a digest changes | US2 scenario 4 |

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous spec-ahead run).

- Q: Are all changes of a layer listed, or only the first ones? → A: all of them, in a stable order (tick, track, channel, kind),
  with the count; the fixtures are small and a truncated list would hide a sound change.
- Q: Does the mg:key exact-mode text count as notation? → A: yes; key signatures and their mg:key text are both notation (seen).
- Q: Is a velocity-only change a note change? → A: yes, it is heard and listed in the notes layer as `changed`, with both
  velocities.

### Session 2026-12-23

- Q: Which layer outcome wins when metadata and notation both change and nothing is heard? → A: (reader acac, requirements.md #6) structure_only when any notation change exists, metadata_only when only metadata changed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A metadata or structure change shows no sound change (Priority: P1)

A musician compares two exports and sees that only names, texts or markers changed, with 0 sounding changes.

**Independent Test**: two files that differ in a track name and in track order, with equal notes, give the outcome
`metadata_only`, 0 sounding changes and a different byte hash.

**Acceptance Scenarios**:

1. **Given** file B equal to A except a renamed track and a different track order, **When** compared by layers, **Then** the
   layer outcome is `metadata_only`, the metadata layer lists the rename and the order, and the sounding layer is 0.
2. **Given** B equal to A except the key signature and the time signature, with the same note stream, **When** compared,
   **Then** the outcome is `structure_only` and the notation layer lists both changes with their bars, and the sounding layer is
   0.
3. **Given** B equal to A except that the section markers are gone, **When** compared, **Then** the outcome is `structure_only`
   and the notation layer lists each lost marker.

### User Story 2 - A sound change is never hidden (Priority: P1)

**Independent Test**: a one-note pitch change with equal metadata gives `sounding` with 1 note change.

**Acceptance Scenarios**:

1. **Given** one pitch changed and everything else equal, **When** compared, **Then** the outcome is `sounding`, with 1 note
   change and 0 metadata changes.
2. **Given** only the sustain pedal (controller 64) moved from bar 5 to bar 6, with identical note tuples, **When** compared,
   **Then** the outcome is `sounding`, the controller part lists the move at bars 5-6, and the note part is 0. **Given** instead
   the whole track transposed up 2 semitones, **Then** the note part lists every note and the controller part is 0.
3. **Given** a bank select or program change rewritten on one channel, **When** compared, **Then** the program part names the
   channel and both programs.
4. **Given** a tempo change, **When** compared, **Then** the timing part lists it, separately from notes and programs.

### User Story 3 - Heard and seen are named (Priority: P2)

**Independent Test**: the report labels each layer `heard` or `seen`, and every listed change has its bar and beat (or the
whole-file scope for names and order).

**Acceptance Scenarios**:

1. **Given** a comparison with changes in every layer, **When** shown, **Then** metadata and notation are labelled `seen`, and
   notes, timing, programs and controllers are labelled `heard`.

### User Story 4 - Bytes, files and re-encoding (Priority: P2)

**Acceptance Scenarios**:

1. **Given** B re-encoded from A (format 0 against format 1, running status, the same events in another order at one tick),
   **When** compared by layers, **Then** the outcome is `identical`, with `bytes_identical` false.
2. **Given** two byte-equal files with different file times, **When** compared, **Then** the outcome is `identical`, and the
   report records no file time.

### Edge Cases

- Different PPQ: B's ticks are scaled to A's, as MG-3334 does; a tick that does not scale exactly is marked `exact: false`.
- MidiGenesis song marks (mg:chord, mg:role) count as notation, because they carry the plan and not sound.
- A SysEx message counts as heard, because it can change a synthesizer.
- One file unreadable: the command fails as `smf diff` does today; no layer report is made.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The command `studio smf diff --what layers` MUST compare two MIDI files in these layers:
  - metadata: track names, text, copyright, instrument names, track order, sequencer-specific events, and every other meta type (sequence number,
  channel prefix, port, SMPTE offset);
  - notation: markers, cue points, lyrics, key signatures, time signatures, song marks;
  - notes;
  - timing: tempo;
  - programs: program change, bank select;
  - controllers: other controllers, pitch bend, pressure, SysEx.
- **FR-002**: The layer outcome (`layer_outcome`) MUST be `identical`, `metadata_only`, `structure_only` or `sounding`. Any heard
  change makes it `sounding`. Otherwise it is `structure_only` when any notation change exists, and `metadata_only` when only
  metadata changed. The existing `outcome` field keeps its two values: `identical` exactly when the layer outcome is
  `identical`, otherwise `different`.
- **FR-003**: Each layer MUST give its count and all its changes in a stable order (tick, track, channel, kind), each with its bar and beat in A's metre. Names and track order use
  the scope `file`.
- **FR-004**: Notes MUST be compared by (channel, pitch, start, length, velocity) whatever track they are on, so that a track
  reorder alone is metadata. A note whose pitch or start changes is one `lost` plus one `added` change; only a change in length or
  velocity alone is `changed`.
- **FR-005**: The report MUST give `bytes_identical` separately from the outcome, and record no file time.
- **FR-006**: Every other `--what` value, and the output without `layers`, MUST stay byte-identical to today. The one exception is
  the `studio.usage.what` error message, which names the new value.
- **FR-007**: No provider call, no file written, Qt-free core.

### Key Entities

- **Layer change**: layer, kind (`added`, `lost` or `changed`), track, channel, bar, beat, offset, value in A, value in B.
- **Layer report**: schema `mg.smf.layers/1` inside the `mg.smf.diff/1` reply, layer outcome (what "outcome" means in the scenarios above), bytes_identical, and per layer: heard or seen, count and changes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each of the 10 fixture pairs (one per source ask), the outcome and the per-layer counts equal the planted
  values in 10 of 10.
- **SC-002**: The 0 sounding changes for the metadata-only and the marker-loss pairs hold in 2 of 2.
- **SC-003**: Existing `smf diff` outputs are byte-identical, in 100% of the MG-917 and MG-3334 cases.

## Assumptions

- The work fits about 2.5 h, so no split is needed.
- MusicXML comparison is out of scope; the ask is about MIDI files.
- Located note events stay with MG-3334. This feature reuses its bar and beat placement.
