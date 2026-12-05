# Contract: metamorphic relation library (MG-707, R6-136)

Status: engineering contract for Round 6 theme T24 (metamorphic and property-based robustness). Every metamorphic
relation a Round 6 feature or experiment uses is one entry of this catalogue: a named, deterministic transform with an
inverse, a footprint and a declared expectation per component class. Implemented in mg_core (Qt-free, offline):
`include/midigenesis/analysis/metamorphic_relations.h`, `src/analysis/metamorphic_relations.cpp`. Tests:
`core.r6_metamorphic_transforms`, `core.r6_metamorphic_inverse`. Informs paper reasons C13-R1, C20-R2, C03-R1 and moves
no claim reason.

Basis: Chen, T. Y. et al. (2018) "Metamorphic Testing: A Review of Challenges and Opportunities", ACM Computing
Surveys 51(1), doi:10.1145/3143561 (relations as necessary properties over source/follow-up pairs); Segura, S. et al.
(2016) "A Survey on Metamorphic Testing", IEEE TSE 42(9), doi:10.1109/TSE.2016.2532875 (relation patterns: inverse,
equivalence, permutation; relation catalogues).

Expectation kinds: `invariant` (value unchanged within tolerance), `equivariant` (value moves by the stated map),
`known-change` (direction stated), `undeclared` (no claim). Case outcomes: `applied`, `identity` (the parameter maps
the song to itself, e.g. one track), `inapplicable` (with a reason code; counted, never clamped or coerced).

Round-trip rule: for every relation with an inverse, forward then inverse gives an SMF (current export version)
byte-identical to the original on every applicable case of the 24 R6-004 songs (tests/fixtures/r6/main/songs) and the
constructed fixtures (tests/r6/metamorphic/fixtures). Enharmonic respelling compiles to a byte-identical SMF in the
engine-free case and is its own inverse. A transform that changes anything outside its footprint, or a declared map
that does not hold, is a violation reported by the declared-change check.

## Relations (catalogue order, stable names)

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

## Component classes and expectation table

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

## Footprints and the declared-change check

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

## Reason codes and parameter errors

`inapplicable` reasons: `transpose.out_of_range`, `tempo_scale.not_invertible`, `tempo_scale.out_of_range`,
`time_shift.before_start`. Invalid parameters fail with `mr.bad_parameter` (`channel_remap.drum_channel`,
`section_reorder.first_fixed`, `time_shift.not_sub_beat`, not a permutation, size mismatch). No CLI, MCP tool or exit
code is added; experiments report verdicts in their own result.outcome.

## Scope notes

- Section reorder: permutations of SECTION blocks that keep the first section first; section-local values permute,
  song-level recurrence values are `undeclared` unless a metric card says otherwise.
- Respelling: KEY, modulation tonics and roman numerals are not respelled; double accidentals and names without a
  valid twin are left unchanged and counted.
- Offline only: zero outbound connections, no provider, 0 USD.

## Observed coverage (core.r6_metamorphic_inverse, 2026-12-05)

Set: 24 R6-004 songs, 4 constructed fixtures, 1 in-test score (29 scores). Every applicable case round-trips to a
byte-identical SMF; every grid value has at least one applied case.

- transpose +/-1..11: 29/29 applied for every amount.
- tempo_scale: x0.5 and x0.75 29/29; x1.5 and x2 15/29 (14 `tempo_scale.not_invertible`: the rounded tempo of those
  songs cannot be restored exactly).
- time_shift: positive whole-bar and sub-beat shifts 29/29 (ppq/2 is not a sub-beat in the two 6/8 songs); negative
  shifts apply only where the start is empty (the in-test score); MGL songs start their first section at bar 1, so they
  are `time_shift.before_start`.
- track_reorder, channel_remap: every permutation tried applies (channel 10 never left or entered).
- enharmonic_respell: black_keys 23 applied / 5 identity, full 28 applied; respelled twice = the original document;
  the engine-free fixtures and also all 24 R6-004 songs (with engines) compile to a byte-identical SMF.
- section_reorder: every rotation and the reversal that exists for a song applies (3 two-section songs: identity).
