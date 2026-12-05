# Implementation Plan: Metamorphic relation library

**Branch**: `feat/mg-707-metamorphic-relations` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/707-mg-707-metamorphic-relation-library/spec.md` (MG-707, R6-136)

## Summary

One Qt-free catalogue of the seven metamorphic relations Round 6 uses (transposition, tempo scaling, time shift,
track reorder, channel remap, enharmonic respelling, section reorder). Each relation is a named, deterministic,
pure transform on the score of record (`mg::Composition`) and, for respelling and section order, on the MGL plan
(`mg::mgl::Document`), with an inverse, a footprint (the score parts it may change) and an expectation table (one of
`invariant`, `equivariant`, `known-change`, `undeclared` for each of 15 component classes). A declared-change check
compares input and output and reports every change outside the footprint and every declared change that did not
happen as stated. Two CTest programs prove the catalogue (`core.r6_metamorphic_transforms`) and the byte-identical SMF
round trip over the 24 R6-004 songs and constructed fixtures (`core.r6_metamorphic_inverse`). Basis: Chen et al. 2018,
doi:10.1145/3143561 (metamorphic testing review: relations as necessary properties over input/output pairs); Segura
et al. 2016, doi:10.1109/TSE.2016.2532875 (survey: relation catalogues, inverse/equivalence relation patterns).

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64), CMake presets

**Primary Dependencies**: mg_core only (core score, midi SMF writer, mgl parser/compiler/format, theory chord
spelling). No Qt, no network, no file I/O inside the library.

**Storage**: N/A (pure functions; tests read fixture files)

**Testing**: CTest via `mg_test_program(mg_core_tests ...)` programs in `tests/core/CMakeLists.txt`; sources under
`tests/r6/metamorphic/`

**Target Platform**: Windows x64 (Release and the Qt-free core preset)

**Project Type**: library module in mg_core (analysis)

**Performance Goals**: the inverse test (24 songs + fixtures, full parameter grids) completes in under 120 s in
Release on the gate machine; each transform is linear in the event count.

**Constraints**: Qt-free, offline, deterministic (no clock, no randomness: parameters are explicit), no clamping, no
silent coercion; inapplicable cases reported with a reason.

**Scale/Scope**: 7 relations, 15 component classes, 24 R6-004 songs plus 4 constructed MGL fixtures and in-test constructed scores (e.g. a score without sections and with empty leading bars, so negative whole-bar shifts have applied cases).

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status | How |
|-----------|--------|-----|
| I Native Windows toolchain | PASS | C++20/MSVC/CMake presets only; no new dependency |
| II Offline deterministic core | PASS | pure functions in mg_core analysis; no Qt/network include; byte-identical SMF is the oracle |
| III Modular engines | PASS | analysis module depends on core, midi, mgl, theory (existing directions) |
| IV Verified MIDI correctness | PASS | round trip compared on written SMF bytes; existing writer reused, not modified |
| V Test-first | PASS | tests written first (fail to link/fail without the library), evidence under `.autonomy/evidence/MG-707/` |
| VI Honest quality | PASS | relations are checks, not quality claims; coverage (applied/identity/inapplicable) printed, never hidden |
| VII Provenance/privacy | PASS | constructed fixtures written for the project, no copied music; logs contain no user paths |

Post-design re-check (after Phase 1): PASS, no violations; Complexity Tracking empty.

## Design

### Relations (catalogue order, stable names)

| # | Name | Acts on | Parameters (test grid) | Inverse |
|---|------|---------|------------------------|---------|
| 1 | `transpose` | Composition | k in +/-1..11 semitones (all 22) | `transpose` -k |
| 2 | `tempo_scale` | Composition | s in {0.5, 0.75, 1.5, 2} | `tempo_scale` 1/s |
| 3 | `time_shift` | Composition | whole bars n in {1, 2, 4}; sub-beat d in {ppq/4, ppq/2, ppq/3 when integral}; negative values too | `time_shift` with the opposite value |
| 4 | `track_reorder` | Composition | permutation of track indices (grid: rotations r=1..T-1, reversal) | inverse permutation |
| 5 | `channel_remap` | Composition | permutation of channels 0..15 with 9 fixed (grid: rotations r=1..14 over the 15 non-drum channels, swap 0<->1) | inverse permutation |
| 6 | `enharmonic_respell` | MGL Document (Composition: identity) | mode `black_keys` or `full` | itself (involution) |
| 7 | `section_reorder` | MGL Document | permutation of section indices with 0 fixed (grid: rotations of 1..S-1, reversal of 1..S-1) | inverse permutation |

Transform semantics:

- **transpose k**: every note of every track whose channel is not 9 moves by k; chord events: root, pitch classes and
  bass move by k (mod 12) and the symbol is re-spelled from the parsed chord for the new key with
  `theory::keyPrefersFlats` (the rule `mgl::transposeHarmony` uses for MGL harmony); roman text unchanged; song key
  and key changes: tonic +k mod 12. Any pitched note outside 0..127 after the move makes the case `inapplicable`
  (`transpose.out_of_range`), nothing is clamped.
- **tempo_scale s**: every tempo change gets `round(micros / s)` microseconds per quarter; tick positions, meters and
  all events unchanged. `inapplicable` (`tempo_scale.not_invertible`) when for any tempo change
  `round(round(m/s) * s) != m`, or the result is outside 1..0xFFFFFF (`tempo_scale.out_of_range`). x0.5 and x0.75 are
  always invertible (exact / error <= 3/8 us); x1.5 and x2 are when the rounding loses nothing.
- **time_shift whole bars n** (n > 0): inserts n bars in the meter of bar 0 at the start: notes, controls, chord events
  and tempo changes at tick > 0 move by n * ticksPerBar(0); meter changes at bar > 0, key changes and sections move
  by n bars; the tick-0 tempo and bar-0 meter stay. n < 0 removes the first |n| bars and is `inapplicable`
  (`time_shift.before_start`) when any note, control, chord, section start, key change, tempo change (0 < tick <
  delta) or meter change (0 < bar < |n|) lies in them.
- **time_shift sub-beat d** (0 < |d| < ticksPerBeat(0)): notes, controls and chord events move by d ticks; tempo,
  meter, key and section maps stay. `inapplicable` (`time_shift.before_start`) when an event would start before tick 0;
  `time_shift.not_sub_beat` (invalid parameter) when |d| >= ticksPerBeat(0) or d = 0.
- **track_reorder p**: `out.tracks[i] = in.tracks[p[i]]`; nothing else changes. One track: `identity`.
- **channel_remap p**: each track whose channel c != 9 gets channel p[c]; p must be a permutation of 0..15 with
  p[9] = 9 (otherwise the call fails with `channel_remap.drum_channel`, invalid parameter). Tracks on channel 9 are
  untouched; because p is a bijection fixing 9, no track enters channel 9.
- **enharmonic_respell mode**: on the MGL document, every pitch name (theme motif notes, interval motif start, motif
  transform axis, patch note pitch, register bounds) and every absolute chord symbol root and slash bass (harmony bars,
  repeat groups included) is replaced by its enharmonic twin. `black_keys`: C#<->Db, D#<->Eb, F#<->Gb, G#<->Ab,
  A#<->Bb. `full`: black_keys plus B<->Cb, E<->Fb, C<->B#, F<->E# with the octave number adjusted so the MIDI number is
  unchanged (C4 <-> B#3, B3 <-> Cb4). Double accidentals, roman numerals, KEY and modulation tonics are not touched;
  names whose twin is not a valid MGL pitch (outside octave -1..9) or a chord whose respelled symbol does not parse to
  the same root, quality and bass are left unchanged and counted (`unchanged`). On the Composition the transform is the
  identity (the score stores MIDI numbers).
- **section_reorder p**: `out.sections[i] = in.sections[p[i]]`, p[0] = 0 required (`section_reorder.first_fixed`);
  tracks, harmonies, themes and patches untouched (they refer to sections by name). One or two sections: `identity`.

### Component classes and expectation table

Component classes (15): `pitch_absolute`, `pitch_relative`, `key`, `spelling`, `onset_ticks`, `metre_position`,
`bar_relative`, `duration_ticks`, `seconds`, `tempo`, `per_track`, `channel`, `section_local`, `song_recurrence`,
`drums`.

| class | transpose | tempo_scale | time_shift (bars) | time_shift (sub-beat) | track_reorder | channel_remap | enharmonic_respell | section_reorder |
|---|---|---|---|---|---|---|---|---|
| pitch_absolute | equivariant (+k) | invariant | invariant | invariant | invariant | invariant | invariant | undeclared |
| pitch_relative | invariant | invariant | invariant | invariant | invariant | invariant | invariant | undeclared |
| key | equivariant (+k mod 12) | invariant | invariant | invariant | invariant | invariant | invariant | invariant |
| spelling | known-change (re-spelled for the new key) | invariant | invariant | invariant | invariant | invariant | known-change (every respellable name becomes its twin) | invariant |
| onset_ticks | invariant | invariant | equivariant (+n bars) | equivariant (+d) | invariant | invariant | invariant | known-change (material moves with its section) |
| metre_position | invariant | invariant | invariant | known-change (onsets later by d within beat/bar; earlier for d<0) | invariant | invariant | invariant | undeclared |
| bar_relative | invariant | invariant | invariant | undeclared | invariant | invariant | invariant | undeclared |
| duration_ticks | invariant | invariant | invariant | invariant | invariant | invariant | invariant | undeclared |
| seconds | invariant | equivariant (x 1/s) | equivariant (+ length of n bars) | undeclared | invariant | invariant | invariant | undeclared |
| tempo | invariant | equivariant (x s) | invariant | invariant | invariant | invariant | invariant | invariant |
| per_track | invariant | invariant | invariant | invariant | equivariant (permuted by p) | invariant | invariant | undeclared |
| channel | invariant | invariant | invariant | invariant | invariant | equivariant (mapped by p, 10 fixed) | invariant | invariant |
| section_local | invariant | invariant | invariant | undeclared | invariant | invariant | invariant | equivariant (permuted by p) |
| song_recurrence | invariant | invariant | invariant | undeclared | invariant | invariant | invariant | undeclared |
| drums | invariant | invariant | invariant | undeclared | invariant | invariant | invariant | undeclared |

`time_shift` has two expectation columns (bars and sub-beat) under one relation name; the catalogue entry exposes
both variants (`time_shift` with `unit = bars | ticks`). Tolerances: `invariant` absolute 1e-9 for real values unless a
metric card states otherwise; `tempo_scale` tempo `equivariant` within 0.5 us per quarter, seconds within relative
1e-6 (rounding to whole microseconds).

### Footprints and the declared-change check

Score-of-record components compared by the check (tracks aligned by stable id when ids are unique, otherwise by
index): `pitched_note_pitch`, `drum_note_pitch`, `note_timing` (start), `note_attributes` (duration, velocity,
articulation, lock, motif id, id), `controls`, `track_meta` (name, role, program, engine, flags, group), `track_channel`,
`track_order`, `chord_pitch` (root, pitch classes, bass), `chord_symbol` (symbol text), `chord_timing`, `key`
(key and key changes' keys), `key_timing` (key change bars), `tempo_map`, `meter_map`, `sections`, `song_meta`
(title, ppq, seed, metadata, declared flags, motifs, nextId).

| relation | footprint (may change) | declared map checked |
|---|---|---|
| transpose | pitched_note_pitch, chord_pitch, chord_symbol, key | each pitched note +k; chord root/pcs/bass +k mod 12; key tonics +k mod 12 |
| tempo_scale | tempo_map | each tempo = round(m/s), ticks equal |
| time_shift bars | note_timing, controls, chord_timing, tempo_map, meter_map, key_timing, sections | every moved tick +delta, bars +n |
| time_shift sub-beat | note_timing, controls, chord_timing | every note/control/chord tick +d |
| track_reorder | track_order | out[i] == in[p[i]] |
| channel_remap | track_channel | channel c -> p[c], channel 9 unchanged and never entered |
| enharmonic_respell | none on the score (identity) | Composition equal |
| section_reorder | (MGL) section order | out.sections[i] == in.sections[p[i]], every other statement equal |

MGL-level check for respelling: the two documents are equal after replacing every pitch name by its MIDI number and
every absolute chord symbol by its parsed (root pc, quality, bass pc) — and the count of changed names equals the
count reported by the transform.

### Interfaces (header `include/midigenesis/analysis/metamorphic_relations.h`, namespace `mg::analysis::mr`)

See [contracts/metamorphic-relations-api.md](contracts/metamorphic-relations-api.md). Summary: `catalogue()`,
`findRelation(name)`, `transpose`, `scaleTempo`, `shiftTime`, `reorderTracks`, `remapChannels`, `respellComposition`,
`respellDocument`, `reorderSections`, `invertPermutation`, `checkDeclared(...)`, `smfBytes(const Composition&)`. Each
transform returns a `CaseResult<T>` with outcome `applied | identity | inapplicable`, a reason code, the transformed
value and counts; invalid parameters return a failed `Result` (`mr.bad_parameter`).

### Tests

- `core.r6_metamorphic_transforms` (`tests/r6/metamorphic/transforms_check.cpp`): catalogue completeness (7 entries,
  15 classes each, unique names, valid kinds); each transform on constructed fixtures and on every R6-004 song passes
  `checkDeclared`; drum channel 10 never remapped (all rotations); transposition out of range -> `inapplicable`, no
  clamping; planted faults (velocity change, drum transposition, wrong amount) detected by `checkDeclared`;
  respelling changes names but compiles to identical SMF for engine-free fixtures; R6-004 songs results reported.
  Prints `r6_metamorphic_transforms_check: OK`.
- `core.r6_metamorphic_inverse` (`tests/r6/metamorphic/inverse_check.cpp`): for every song (24 R6-004 + fixtures) and
  every relation and grid value: forward then inverse, compare `writeSmf(compositionToSmf(...))` bytes with the
  original; MGL relations compare `sameAst` and the compiled SMF; per-relation counts applied/identity/inapplicable
  printed; at least one applied case per relation and per grid value across the set; a planted broken inverse is
  detected. Prints `r6_metamorphic_inverse_check: OK`.

### Evidence

`.autonomy/evidence/MG-707/<utc>/` with the logs of both tests (command, exit code, log sha256, revision) and the
count check; the `core.r6_metamorphic_transforms` log is the named evidence.

## Project Structure

### Documentation (this feature)

```text
specs/707-mg-707-metamorphic-relation-library/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/metamorphic-relations-api.md
├── checklists/
└── tasks.md
docs/lab/engineering/rounds/round6/contracts/metamorphic-relations.md   # deliverable: the relation catalogue contract
```

### Source Code (repository root)

```text
include/midigenesis/analysis/metamorphic_relations.h   # new (mg_core, Qt-free)
src/analysis/metamorphic_relations.cpp                 # new (picked up by the src/CMakeLists.txt glob)
tests/r6/metamorphic/transforms_check.cpp              # new
tests/r6/metamorphic/inverse_check.cpp                 # new
tests/r6/metamorphic/fixtures/*.mgl                    # new constructed songs (engine-free, written for the project)
tests/core/CMakeLists.txt                              # two test registrations appended (minimal edit)
```

**Structure Decision**: existing single-project layout; the library joins `src/analysis` (glob, no CMake list edit);
tests follow the R6 pattern (`tests/r6/<area>/`, registered in `tests/core/CMakeLists.txt`).

## Assumptions

- Section reorder scope: permutations of SECTION blocks in MGL that keep the first section first; section-local values
  must permute, song-level recurrence metrics are `undeclared` unless the metric card says otherwise.
- The R6-004 songs are `tests/fixtures/r6/main/songs/main-01..24.mgl`, compiled with the default compile options
  (seed 1, built-in registry); a song that does not compile fails the test (it is a frozen fixture).
- "Engine-free case": the constructed fixtures `tests/r6/metamorphic/fixtures/` have no ENGINE track; the R6-004 songs
  (which use engines) are respelled too and their SMF comparison is reported; a difference there is printed as a
  finding and fails the test only for the engine-free fixtures (spec acceptance scenario 2.3).
- Tempo scaling rounds to the whole microsecond per quarter (what an SMF stores) and checks exact invertibility; this
  replaces an exact-divisibility rule that would leave most songs inapplicable for x0.75/x1.5 (research.md R2).
- Sub-beat grid uses ppq/4, ppq/2 and ppq/3 (ppq/3 only when integral and below the beat length).
- Composition-level transposition re-spells chord symbols for the new key; the round trip therefore compares the
  exported SMF bytes (chord symbols are not written to SMF) and the Composition up to chord-symbol spelling.

## Known issues

- (analyze U1, MEDIUM) SC-006's Qt-free core build is not run in the slot (B6); the lead's gate builds and tests
  windows-msvc-core-release, and `governance.qt_free_core` guards the boundary.
- (analyze F1, LOW) SC-002 names only the R6-004 songs, while FR-011's minimum coverage also counts the constructed fixtures; kept as written.

## Complexity Tracking

No violations.
