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

### Session 2026-12-31

Research's outside read of 2026-12-25 (group ZBB); its sentences are taken over.

- Q: Does the order of events within one tick matter? → A: yes, within one track and channel, when a value in force at a note or
  after the tick differs (FR-004b).
- Q: Is a note-on that never ends compared? → A: yes, with length null; it is heard (FR-004c).
- Q: How are two tick resolutions compared? → A: as exact fractions, never cut to whole ticks (FR-004d).
- Q: Which texts are notation? → A: every text event (meta type 0x01) that begins with `mg:` (FR-001). A track name, a copyright or an
  instrument name that begins with `mg:` stays metadata.
- Q: Does the reply say what it does not compare? → A: yes, as a list of codes (FR-005).

Research ruling 452 (2026-12-31):

- Q: Does the order of a note-off within a tick matter? → A: against a note-on of the same key and against controllers 64 and 66, yes
  (FR-004b). Against another key, and among note-offs, it is not compared (FR-005).
- Q: And SysEx? → A: a different order within a tick is noticed, not judged: the place goes into `order_unknown`, and the files
  aren't identical (FR-004e). Judging it is MG-5387.
- Q: Several tracks use one channel on one tick; when is the order defined after all? → A: (ruling 453) when no two of them conflict
  (FR-004b). Trying the orders of the tracks isn't enough: bank 1, program 5 in one track and bank 2, bank 1 in the other give
  program 5 of bank 1 in both orders, and of bank 2 when they are mixed.
- Q: Does an entry in `order_unknown` prevent `identical`? → A: yes, with an outcome of its own (FR-002).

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
   the whole track transposed up 2 semitones, **When** compared, **Then** the note part lists every note and the controller part is 0.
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

1. **Given** B re-encoded from A (format 0 against format 1, running status, the same events, where the order within one tick
   differs only between different channels or between seen events), **When** compared by layers, **Then** the outcome is
   `identical`, with `bytes_identical` false.
2. **Given** two byte-equal files with different file times, **When** compared, **Then** the outcome is `identical`, and the
   report records no file time.
3. **Given** B with bank select and program change swapped at one tick before a note, or with two values of one controller swapped
   at one tick, **When** compared, **Then** the outcome is `sounding` with one change in the programs or the controllers layer.
4. **Given** B with one more note-on that never ends, **When** compared, **Then** the outcome is `sounding` and the notes layer
   lists that note with length null.
5. **Given** A at 480 ticks per quarter with a note at tick 1920 and B at 960 with the same note at tick 3841, **When** compared
   as A against B and as B against A, **Then** both outcomes are `sounding`, with lost and added exchanged.
6. **Given** a key that ends and starts again at one tick and B with the two swapped, or the pedal pressed before instead of after a
   note-off, **When** compared, **Then** the outcome is `sounding` with one change in the notes or the controllers layer.
7. **Given** two SysEx messages swapped in one tick, **When** compared, **Then** the outcome is `order_unknown` and the place is listed.
   **Given** A of format 1 with a GM reset in one track and a program change of another track on the same tick, and B with both in one track,
   **When** compared, **Then** the outcome is `order_unknown` and the place is listed. **Given** A against a file with the same tracks in the
   same order, **When** compared, **Then** the outcome is `identical` (backlog.mg3335.sysex_order).
8. **Given** A of format 1 with two tracks that have events of one channel on one tick and conflict there (FR-004b, a to d), and B with the
   same events in one track, **When** compared, **Then** the outcome is `order_unknown`, `outcome` is `different`, and one place is listed
   with its channel, bar and beat. **Given** A twice, **When** compared, **Then** the outcome is `identical` (backlog.mg3335.order_unknown,
   backlog.mg3335.order_rules, cli.r7_smf).
9. **Given** A of format 1 with tracks that share a channel and a tick without a conflict (drums split over tracks, the same pedal value in
   two tracks, equal note-ons), and B with the same events in one track, **When** compared, **Then** the outcome is `identical` and no place
   is listed (backlog.mg3335.order_no_conflict, backlog.mg3335.order_rules).
10. **Given** any two files, **When** compared by layers, **Then** the reply lists in `not_compared` exactly `release_velocity`,
    `end_of_track`, `time_signature_clocks`, `unmatched_note_off` and `note_off_order`. **Given** two files that differ only in the order of a
    note-off and a note-on of another pitch, **When** compared, **Then** the outcome is `identical` and the same reply names `note_off_order`
    (backlog.mg3335.edge_marks_sysex, backlog.mg3335.order_in_tick, cli.r7_smf).

### Edge Cases

- Different PPQ: ticks are compared as exact fractions (FR-004d). The shown tick is B's position in A's ticks, rounded down; a
  start or a length that does not scale exactly is marked `exact: false`.
- MidiGenesis texts (`mg:chord`, `mg:role`, `mg:key`, `mg:section`, `mg:motif`, `mg:declare` and every other text event, meta type 0x01,
  that begins with `mg:`) count as notation, because they carry the plan and not sound.
- One channel used by two tracks at one tick: a file of format 1 doesn't define the order between them. Only when they conflict there
  (FR-004b, a to d) does the place go into `order_unknown`; without a conflict the order makes no difference and nothing is listed.
- A SysEx message counts as heard, because it can change a synthesizer.
- One file unreadable: the command fails as `smf diff` does today; no layer report is made.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The command `studio smf diff --what layers` MUST compare two MIDI files in these layers:
  - metadata: track names, text, copyright, instrument names, track order, sequencer-specific events, and every other meta type (sequence number,
  channel prefix, port, SMPTE offset);
  - notation: markers, cue points, lyrics, key signatures, time signatures, every text event (meta type 0x01) that begins with `mg:`;
  - notes;
  - timing: tempo;
  - programs: program change, bank select;
  - controllers: other controllers, pitch bend, pressure, SysEx.
- **FR-002**: The layer outcome (`layer_outcome`) MUST be `identical`, `metadata_only`, `structure_only`, `order_unknown` or `sounding`. Any
  heard change makes it `sounding`. Otherwise it is `order_unknown` when a place is listed there, `structure_only` when any notation change exists, and `metadata_only` when only
  metadata changed. The existing `outcome` field keeps its two values: `identical` exactly when the layer outcome is
  `identical`, otherwise `different`.
- **FR-003**: Each layer MUST give its count and all its changes in a stable order (tick, track, channel, kind), each with its bar and beat in A's metre. Names and track order use
  the scope `file`.
- **FR-004**: Notes MUST be compared by (channel, pitch, start, length, velocity) whatever track they are on, so that a track
  reorder alone is metadata. A note whose pitch or start changes is one `lost` plus one `added` change; only a change in length or
  velocity alone is `changed`.
- **FR-004b**: Within one track, channel and tick, the order of bank, program, controller, bend, pressure and note-on events MUST
  be compared. If it differs so that a value in force at a note, or after the tick, differs, it is one change in the programs or
  controllers layer, with the events of that tick in both orders. The order of a note-off against a note-on of the same
  channel and pitch, and against controllers 64 and 66 of the same channel, is compared too. A difference is one change in the notes
  layer or the controllers layer. The events that both files have at the tick are compared; a lost, added or changed event is listed as
  itself. Two tracks with the same channel on one tick conflict when
  a. both set the same value, and not every setting of it on the tick is the same;
  b. one sets a value that an event of the other reads before or without setting it itself: a note-on reads every value, a
     program change the bank, data entry the parameter number, a note-off pedals 64 and 66;
  c. both have a note-on or note-off of the same pitch, unless all of them are equal note-ons or all are note-offs;
  d. one has controller 96, 97 or 120 to 127, and the other has any event of the channel.
  Without a conflict in either file the order of the tracks is free, and the two results are compared. With a conflict in either file the
  place goes into `order_unknown`, unless the tracks and their events stand in the same order in both files.
- **FR-004c**: A note-on without a note-off MUST be listed in the notes layer with length null, and is heard.
- **FR-004d**: Ticks of files with different resolutions MUST be compared as exact fractions, so swapping A and B gives the same
  outcome with lost and added exchanged.
- **FR-004e**: If the order of SysEx messages within a tick of one track differs, among themselves or against channel events of that
  track, the place goes into `order_unknown`, with channel -1. A SysEx message conflicts with every channel event and every SysEx of
  another track on the tick; the last sentence of FR-004b then holds. So a format 0 copy of a file with a GM reset in one track and
  the programs in others is `order_unknown`, and a file with the same tracks in the same order is `identical`.
- **FR-005**: The report MUST give `bytes_identical` separately from the outcome, and record no file time. It MUST list what it
  doesn't compare (`not_compared`): release velocity, end of track, the clock values of a time signature, a note-off that ends no
  note, and the order of note-offs within a tick among themselves and against a note-on of another pitch. A note-off after a note-on of another pitch can be heard on a sound that plays one voice (mono).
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
- **SC-004**: Each of the planted pairs of FR-001 and FR-004b to FR-004d (bank and program swapped; controller 7 with 0 and 100 swapped;
  a hanging note; tick 1920 at 480 against 3841 at 960, both ways; `mg:section` removed) gives its outcome, 5 of 5. The code before
  this session calls the first four `identical` and the fifth `metadata_only`.
- **SC-003**: Existing `smf diff` outputs are byte-identical, in 100% of the MG-917 and MG-3334 cases.
- FR-007 has no measure of its own and holds by construction: the comparison is a function of two files read into memory; it makes no
  provider and writes nothing.

## Assumptions

- The work fits about 2.5 h, so no split is needed.
- MusicXML comparison is out of scope; the ask is about MIDI files.
- Located note events stay with MG-3334. This feature reuses its bar and beat placement.
