# Feature Specification: Engine, analyzer and export metamorphic suite

**Feature Branch**: `feat/mg-708-722-stats-validity`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-715 (R6-140) ctest suites applying the R6-136 relations to components, not only
metrics: key-relative engines are transposition-equivariant for the same seed (generate in D equals generate in C
transposed) or are listed as not equivariant; REGISTER and range constraints still hold after transposition; analyzers
(key estimate, chord labels, section boundaries, motif finder) are equivariant under transposition and time shift; SMF
export and import are invariant under channel remap and track reorder up to the declared permutation; MGL respelling
and section reorder compile to the declared result. Acceptance: each engine and analyzer in the catalog has a recorded
verdict per relation (holds / fails with counterexample / not declared); no verdict is missing; failing cases are
recorded, not hidden, and the suite passes on the recorded list; ctest core.r6_mt_engines, core.r6_mt_analyzers,
core.r6_mt_export."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every engine has a recorded transposition verdict (Priority: P1)

A reader of the paper's claims about engines (C03-R1, C15-R4) can look up, for every engine in the generator catalog,
whether running it in a transposed key with the same seed gives the transposed output, and whether its notes stay in
the requested range after the key moves, with a counterexample where they do not.

**Why this priority**: claims that engines are "key-relative" are only as good as a check on every engine; an engine
that silently reads absolute pitch would make transposed briefs incomparable.

**Independent Test**: the engine suite runs every enabled catalog engine on the catalog fixture input and its
transposed copies, computes one verdict per engine and relation, and compares the table with the recorded file.

**Acceptance Scenarios**:

1. **Given** an engine and a transposition k, **When** it runs on the fixture context and on the context transposed by
   k (key, chords and requested range moved by k) with the same seed, **Then** the verdict is `holds` when every output
   note equals the base output moved by k semitones (same onset, duration, velocity and order) for every k, and
   `fails` with the first differing note as counterexample otherwise.
2. **Given** an engine and the transposed context with the requested range left unchanged, **When** it runs, **Then**
   the verdict `register_after_transpose` is `holds` when every note lies inside the requested range for every k, and
   `fails` with the first note outside the range otherwise.
3. **Given** a drum engine (category drums or only the drums role), **When** the table is built, **Then** both
   relations are `not_declared` (drum notes are fixed kit pitches; transposition is not declared for them).
4. **Given** the recorded verdict file, **When** the suite runs, **Then** it passes only if every catalog engine has a
   verdict for every relation, no recorded engine is missing from the catalog and every computed verdict equals the
   recorded one (verdict and counterexample text).

---

### User Story 2 - Analyzers are checked under transposition and time shift (Priority: P1)

The key estimate, the chord labeller, the section segmentation and the motif finder are run on the fixture songs and on
their transposed and time-shifted copies; each analyzer gets a recorded verdict per relation.

**Why this priority**: the paper compares analyzer output across songs in different keys and positions; an analyzer
that changes its answer under a harmless transform would bias those comparisons.

**Independent Test**: the analyzer suite applies transpose (+3, -5) and time_shift (bars +1, +4) to the 24 R6-004 songs
and the in-test score, compares each analyzer's output with the declared expectation and compares the verdict table
with the recorded file.

**Acceptance Scenarios**:

1. **Given** a song and a transposition by k, **When** the key estimate runs (notes-only and shipped modes), **Then**
   the declared expectation is the tonic moved by k with the same scale name (an undefined or tied estimate stays
   undefined or tied); under a time shift the estimate is unchanged.
2. **Given** a song, **When** the chord labeller labels every bar from bar 0 to the bar of the last onset in the
   notes-only key of the song, **Then** under
   transposition by k each label keeps its status and roman numeral and its root moves by k (labelled in the key moved
   by k); under a time shift by n bars the label of bar b equals the label of bar b + n.
3. **Given** a song, **When** the section segmentation runs, **Then** under transposition the segments are unchanged
   and under a time shift by n bars every segment start moves by n bars with the same label and length.
4. **Given** a song and a motif (the first 6 notes, highest note per onset in onset order, of the first non-drum track
   with at least 6 notes), **When** the motif finder runs, **Then** under transposition by k (the motif taken by the
   same rule from the transformed song, so moved by k) the occurrences keep their onsets and types, and under a time
   shift (motif taken the same way, so shifted) every onset moves by the shift.
5. **Given** a relation case the transform cannot apply (out of MIDI range, before the start), **When** the suite
   runs, **Then** the case is counted as inapplicable with its reason, never as a pass or a failure.

---

### User Story 3 - Export and MGL compile follow the declared permutation (Priority: P2)

SMF export followed by import keeps every note under a channel remap and a track reorder, up to the declared
permutation; an MGL respelling compiles to the same SMF bytes and an MGL section reorder compiles to the declared
section order.

**Why this priority**: experiment results move songs through SMF and MGL; the round trip must not depend on channel
numbers, track order or spelling. P2 because MG-707 already checks the transforms themselves.

**Independent Test**: the export suite runs the four relations on the fixture songs and compares the verdict table with
the recorded file.

**Acceptance Scenarios**:

1. **Given** a song and a channel permutation (channel 10 fixed), **When** both the song and its remapped copy are
   exported to SMF and imported again, **Then** each imported track's notes are equal and its channel is the permuted
   channel of the original's import.
2. **Given** a song and a track permutation, **When** both are exported and imported, **Then** the imported tracks of the
   copy are the original's imported tracks in permuted order.
3. **Given** an MGL song and its full enharmonic respelling, **When** both compile, **Then** the SMF bytes are equal;
   every song counts (engine songs included, their engine-free status listed with the per-song result), so a song
   whose engine reads spellings makes the verdict `fails` with that song as counterexample.
4. **Given** an MGL song with at least three sections and a rotation of the sections after the first (the relation keeps section 0 first; with fewer the case is inapplicable), **When** both compile, **Then** the
   compiled section labels follow the declared order and the note count is unchanged.

### Edge Cases

- An engine that fails to run on the fixture input (error result): verdict `fails` with the error code as
  counterexample, never skipped.
- An engine whose output is empty: equivariance holds trivially only when the transposed output is empty too.
- A transposition whose base output would leave MIDI 0..127: the case is inapplicable for that k; when every k is
  inapplicable the verdict is `not_checkable` with the reason.
- A song without sections, chords or a top voice: the affected analyzer case is inapplicable (reason recorded).
- A recorded verdict file that lists a component no longer in the catalog, or misses one in it: the suite fails naming
  each.
- A changed verdict (an engine fixed or broken): the suite fails naming the component, relation, recorded and computed
  verdicts; the file is regenerated only by the explicit write mode and the change is reviewed in the commit.

## Clarifications

### Session 2026-12-06

- Q: Which engines form "the catalog"? → A: Every enabled strategy of the built-in generator registry (the documented
  catalog, MG-059), run on its catalog fixture input (D minor, 128 BPM, 4/4, i-VI-III-VII over 8 bars) with the catalog
  fixture seed 2026.
- Q: Which transpositions and shifts? → A: Engines: k = +3 and k = -5. Analyzers: transpose +3 and -5; time_shift by
  +1 and +4 bars (the R6-136 `bars` variant). Export: channel rotation by 3 and a two-channel swap; track rotation by 1
  and reversal; full respelling; section rotation by 1 (first section fixed, as the relation requires).
- Q: What is compared for engine equivariance? → A: The note list in output order: onset, duration, velocity and pitch
  (pitch moved by k). Ids, motif tags and other metadata are not compared.
- Q: What does "not declared" mean? → A: The relation is not declared for that component (drum engines under
  transposition); it is recorded as `not_declared` and never run. `not_checkable` means every case was inapplicable.
- Q: How is the recorded list updated? → A: Only by running the check with `--write` (regenerates the file in the
  source tree); the test itself only compares. A failing verdict is a recorded result, not a test failure; a verdict
  that differs from the record is a test failure.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The engine suite MUST compute, for every enabled catalog engine, the verdicts `transpose_equivariant`
  and `register_after_transpose`, each `holds`, `fails` (with the first counterexample), `not_declared` or
  `not_checkable` (with the reason).
- **FR-002**: The analyzer suite MUST compute, for the analyzers `key_estimate.notes_only`, `key_estimate.shipped`,
  `chord_labels`, `section_boundaries` and `motif_finder`, a verdict for `transpose` and `time_shift`, with applied,
  inapplicable (by reason) and passed case counts.
- **FR-003**: The export suite MUST compute verdicts for `smf_round_trip` under `channel_remap` and `track_reorder` and
  for `mgl_compile` under `enharmonic_respell` and `section_reorder`, with per-song counts.
- **FR-004**: Each suite MUST compare its computed table with its recorded file (`tests/r6/metamorphic/engines/
  verdicts.json`, `tests/r6/metamorphic/analyzers/verdicts.json`, `tests/r6/metamorphic/export/verdicts.json`) and
  fail naming every missing, extra or differing verdict; it MUST pass when the table equals the record, failing verdicts
  included.
- **FR-005**: A `fails` verdict MUST carry a counterexample that names the case (engine or song, parameter) and the
  first mismatch (expected and actual values).
- **FR-006**: The suites MUST be deterministic (fixed inputs, fixed seed): two runs give byte-identical tables.
- **FR-007**: The suites MUST run offline, read only the fixture directories and recorded files given on the command
  line, and use only the Qt-free core.

### Key Entities

- **Verdict**: {component, relation, verdict (holds | fails | not_declared | not_checkable), cases, applied,
  inapplicable {reason: count}, counterexample or reason}.
- **Verdict file**: {schema `midigenesis.r6.metamorphic_verdicts.v1`, suite, inputs (catalog size or song list),
  verdicts sorted by component then relation}.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of enabled catalog engines and of the five analyzers have a verdict for every relation of their
  suite (0 missing).
- **SC-002**: Every `fails` verdict carries a counterexample (100%).
- **SC-003**: core.r6_mt_engines, core.r6_mt_analyzers and core.r6_mt_export pass against the recorded files, and fail
  when one recorded verdict is altered (checked by a planted mismatch in each suite).
- **SC-004**: Two consecutive runs of each suite produce byte-identical tables.

## Assumptions

- The R6-136 relation library (MG-707), the key-estimate module (MG-736), the span labeller (MG-753), the section
  segmentation (MG-623) and the development detector (MG-680, the motif finder) are on main and unchanged by this feature.
- The MG-711 property harness covers metrics; this feature covers engines, analyzers and export, and reuses the MG-707
  transforms rather than adding new ones.
- Verdicts describe today's components; fixing an engine that fails is a separate change that regenerates the record.
