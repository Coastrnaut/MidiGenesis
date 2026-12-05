# Feature Specification: Metamorphic relation library

**Feature Branch**: `feat/mg-707-metamorphic-relations`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-707 (R6-136) Metamorphic relation library. Why: theme T24 (Metamorphic and property-based robustness); informs paper reasons C13-R1, C20-R2, C03-R1 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: Behaviour: every metamorphic relation used in Round 6 is one named, inverse-checked transform with a declared expectation (C13-R1, C20-R2). Basis: Chen et al. 2018, doi:10.1145/3143561; Segura et al. 2016, doi:10.1109/TSE.2016.2532875. Acceptance scenarios: Every relation round-trips through its inverse to a byte-identical SMF on the R6-004 songs; drum channel 10 is never remapped; enharmonic respelling of every MGL note and chord spelling compiles to the same SMF in the engine-free case; tests named here pass. Failure that must be detectable: A transform fails its own inverse round trip, or changes anything other than what it declares. Any of these means not done."

## Clarifications

### Session 2026-12-05

- Q: Which transposition range? → A: +/-1..11 semitones; notes leaving MIDI 0..127 make the case `inapplicable`, counted, never clamped silently.
- Q: Sub-beat time shift? → A: Declared `known-change` for metre-position metrics and `invariant` for pitch-only metrics; whole-bar shifts are `invariant` for bar-relative metrics.
- Q: Tempo scaling grid? → A: x0.5, x0.75, x1.5, x2 on the tempo map only; tick positions unchanged.
- Q: Enharmonic respelling where? → A: MGL level (note names and chord symbols) because the score of record stores MIDI numbers; the score-of-record case is the identity.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every relation is a named transform with a declared expectation (Priority: P1)

An experiment runner (a person or an agent preparing a Round 6 robustness experiment) needs to apply a metamorphic
relation to a song, for example "transpose up 3 semitones" or "reorder the tracks", and know in advance what the
relation claims about each class of measured value: unchanged, moved by a stated map, changed in a stated direction,
or no claim. Every relation used in Round 6 is listed once in one catalogue, under one stable name, with that
declaration, so no experiment invents its own variant.

**Why this priority**: without one catalogue of named relations with declared expectations, a violation cannot be
told apart from an expected change, and metamorphic results are not comparable between experiments (C13-R1, C20-R2).

**Independent Test**: `core.r6_metamorphic_transforms` lists the catalogue, applies each relation to constructed scores
and to the R6-004 songs and checks that the output differs from the input exactly where the relation declares it may
change, and nowhere else.

**Acceptance Scenarios**:

1. **Given** the relation catalogue, **When** it is listed, **Then** it contains exactly the seven relations
   transposition, tempo scaling, time shift, track reorder, channel remap, enharmonic respelling and section reorder,
   each with a unique stable name, its parameter range, whether it has an inverse, and one expectation kind
   (`invariant`, `equivariant`, `known-change` or `undeclared`) for every component class of measured value.
2. **Given** a score and a relation with valid parameters, **When** the relation is applied, **Then** every part of the
   score the relation does not declare as changed is identical to the input, and the declared parts change as stated
   (for example every pitched note moves by exactly +k semitones under transposition by +k).
3. **Given** a score with a drum track on MIDI channel 10, **When** any channel remap is applied, **Then** the drum
   track stays on channel 10 and no other track is moved onto channel 10.
4. **Given** a transposition whose result would put a note outside MIDI 0..127, **When** it is applied, **Then** the case
   is reported `inapplicable` with a reason and counted, and no note is clamped.
5. **Given** a score with tempo changes, several tracks and notes off the beat, **When** tempo scaling (each factor of
   the grid), time shift (whole bars and sub-beat offsets, positive and negative) and track reorder are applied,
   **Then** the tempo map is scaled and nothing else changes, every event moves by exactly the stated shift (or the case
   is `inapplicable` when an event would move before the song start), and the tracks appear in the permuted order with
   unchanged content.
6. **Given** a deliberately faulty transform that also changes something it does not declare (for example it alters
   note velocities or transposes the drum track), **When** the declared-change check runs on its output, **Then** the
   check reports a violation naming the changed component.

---

### User Story 2 - Every relation round-trips through its inverse to the same MIDI file (Priority: P1)

The same runner needs proof that each transform is exactly what it says and loses nothing: applying a relation and then
its inverse returns the original song, down to the bytes of the exported Standard MIDI File (SMF).

**Why this priority**: a transform that is not exactly invertible silently adds noise to every metamorphic comparison
built on it.

**Independent Test**: `core.r6_metamorphic_inverse` compiles every R6-004 song (24 songs), applies every relation with
every parameter value of its declared grid followed by its inverse, exports both scores as SMF and compares the bytes.

**Acceptance Scenarios**:

1. **Given** any R6-004 song and any relation with an inverse, **When** the relation and then its inverse are applied,
   **Then** the exported SMF is byte-identical to the SMF of the original song, for every parameter value that is
   applicable to that song.
2. **Given** a relation parameter that is not applicable to a song (for example a transposition leaving MIDI 0..127,
   or a tempo factor whose rounded tempo cannot be restored exactly), **When** the round trip is attempted, **Then** the case is
   counted as `inapplicable` with its reason, never as a pass, and the counts per relation are printed in the test log.
3. **Given** an MGL song, **When** every note name and every absolute chord symbol in it is respelled enharmonically
   (for example C#4 as Db4, Bb as A#), **Then** the respelled song compiles to an SMF byte-identical to the original's
   in the engine-free case, and respelling twice gives back the original document.
4. **Given** an MGL song with several sections, **When** its sections are reordered (the first section kept first) and
   then put back by the inverse permutation, **Then** the document is the same as the original and compiles to a
   byte-identical SMF.
5. **Given** a deliberately broken inverse (for example an inverse that transposes by a different amount), **When** the
   round-trip check runs, **Then** it reports a failure naming the relation, the parameter and the song.

---

### Edge Cases

- A transposition that pushes any pitched note outside 0..127 is `inapplicable` for that song and amount, counted,
  never clamped.
- A tempo scaling whose scaled tempo (rounded to the whole microsecond per quarter note a MIDI file stores) cannot be
  restored exactly by the inverse factor, or falls outside the MIDI tempo range, is `inapplicable` for that song and
  factor (it could not round-trip byte-identically).
- A negative time shift that would move any event before the song start is `inapplicable`.
- A song with one track, one section or no free channel makes the corresponding reorder or remap the identity; the
  case is reported as identity, not as a pass of a non-trivial permutation.
- Enharmonic respelling of a spelling with no single-accidental alternative (double sharps and double flats) leaves it
  unchanged and counts it.
- The drum track (MIDI channel 10) is never transposed and never remapped.
- Roman-numeral chords and key declarations are not respelled (they name scale degrees and the key signature, not
  sounding spellings).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The library MUST provide one catalogue with exactly seven named relations: transposition, tempo scaling,
  time shift, track reorder, channel remap, enharmonic respelling and section reorder.
- **FR-002**: Each catalogue entry MUST state its stable name, parameter range, the score form it acts on (score of
  record, MGL plan or both), whether it has an inverse, the parts of the score it may change (its footprint), and one
  expectation kind per component class.
- **FR-003**: Expectation kinds MUST be exactly `invariant` (value unchanged within tolerance), `equivariant` (value
  moves by the stated map), `known-change` (direction stated) and `undeclared` (no claim).
- **FR-004**: Transposition MUST accept +/-1..11 semitones, move every pitched note and the key and chord roots by the
  amount, leave the drum track unchanged, and report `inapplicable` (counted, never clamped) when a note would leave
  MIDI 0..127.
- **FR-005**: Tempo scaling MUST accept the factors x0.5, x0.75, x1.5 and x2, change only the tempo map, keep every tick
  position, and report `inapplicable` when a scaled tempo (rounded to the whole microsecond per quarter note) cannot be
  restored exactly by the inverse factor or leaves the MIDI tempo range.
- **FR-006**: Time shift MUST support whole-bar shifts and sub-beat offsets (a non-zero offset shorter than one beat
  of the song's first meter), and report `inapplicable` when a shift
  would move an event before the song start. A sub-beat shift MUST declare metre-position values `known-change` and
  pitch-only values `invariant`; a whole-bar shift MUST declare bar-relative values `invariant`.
- **FR-007**: Track reorder MUST permute the order of tracks without changing any track's content.
- **FR-008**: Channel remap MUST permute the MIDI channels of pitched tracks and MUST never move a track off or onto
  channel 10 (the drum channel).
- **FR-009**: Enharmonic respelling MUST act on MGL note names and absolute chord symbols, MUST be its own inverse, and
  at the score-of-record level MUST be the identity (the score stores MIDI note numbers).
- **FR-010**: Section reorder MUST permute the SECTION order of an MGL plan while keeping the first section first, and
  its inverse MUST restore the original order.
- **FR-011**: Every relation that has an inverse MUST round-trip to a byte-identical SMF on every applicable case of the
  24 R6-004 songs over its whole parameter grid; inapplicable cases MUST be counted and reported with a reason. Across
  the R6-004 songs and the constructed fixtures, every relation and every value of its parameter grid MUST have at
  least one applied (non-identity) case, so no relation passes on inapplicable cases alone.
- **FR-012**: A declared-change check MUST compare a transform's input and output and report every component that
  changed outside the relation's footprint.
- **FR-013**: The library MUST be deterministic (same input and parameters give the same output), part of the Qt-free
  core, offline, with zero outbound connections and no file or network access of its own.
- **FR-014**: A contract document MUST describe every relation, its parameters, footprint, inverse and expectation
  table, citing Chen et al. 2018 and Segura et al. 2016.
- **FR-015**: The named tests `core.r6_metamorphic_transforms` and `core.r6_metamorphic_inverse` MUST pass and write
  their per-relation applied/inapplicable/identity counts to the test log, which is kept as evidence.

### Key Entities

- **Relation**: a named transform with parameters, footprint, optional inverse and expectation table.
- **Component class**: a class of measured values (for example absolute pitch, intervals, metre position, seconds,
  per-track values, section-local values, song-level recurrence) that an expectation refers to.
- **Expectation**: the declared kind (`invariant`, `equivariant`, `known-change`, `undeclared`) of a relation for one
  component class, with the map or direction where one applies.
- **Case outcome**: the result of applying a relation with one parameter to one song: `applied`, `identity` or
  `inapplicable` (with reason).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 7 of 7 relations are in the catalogue with a name, parameter range, footprint and a complete expectation
  table (one kind for every component class).
- **SC-002**: 100% of applicable round-trip cases over the 24 R6-004 songs and every relation's parameter grid give a
  byte-identical SMF; 0 failures; every inapplicable case is counted with a reason.
- **SC-003**: Under channel remap, 0 tracks leave or enter channel 10 across all songs and permutations tried.
- **SC-004**: Enharmonic respelling gives a byte-identical SMF for 100% of the engine-free songs tested, and respelling
  twice gives back the original document in 100% of the songs.
- **SC-005**: Each planted fault (an undeclared change, a drum transposition, a broken inverse) is detected: 3 of 3.
- **SC-006**: Both named tests pass in the Release build; the library builds in the Qt-free core configuration.

## Assumptions

- "SMF" means the Standard MIDI File written by the product's current MIDI export version; the comparison is on the
  written bytes.
- The feature adds no exit code, CLI command or MCP tool and no new diagnostic codes for users; experiments that use the
  relations report their verdicts in their own result.outcome.
- Constructed fixtures are written for the project (no copied music, no artist imitation); evidence logs contain no
  credentials and no user home paths.

- The R6-004 songs are the 24 MGL songs under tests/fixtures/r6/main/songs (MG-659); they are read, never changed.
- "Engine-free case" means songs whose tracks play only written material (themes, phrases, patches), with no
  generator engine; constructed fixtures cover it, and engine songs are also checked and their result reported.
- The relations run offline only, with zero outbound connections, contact no provider and spend nothing (0 USD); no
  offline behaviour of the product changes; no CLI or MCP command is added by this feature
  (a later feature may expose the catalogue).
