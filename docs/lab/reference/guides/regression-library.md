# Musical regression library (MG-288)

A Qt-free, network-free library of original, hand-constructed musical cases that pins engine and metric behaviour
and proves that metrics respond to the defects they document, while intentional exceptions stay accepted.

- Cases, contrasts and pinned metric list: `tests/support/regression_library.h`
- Tool: `tests/tools/regression_tool.cpp` (links `mg_core` only; built in Debug, Release and the core-only preset)
- Pins: `tests/fixtures/regression/library_vN.txt` (the highest N is checked)

Metric values describe measurable properties, not musical quality. Nothing here was listened to.

## Cases (16 hand-built, 7 categories)

| Category | Cases | Planted property |
|---|---|---|
| good | `good.reference` | MG-257 `c_major_song` (reused fixture): scale melody, block chords, root bass |
| repetition | `repetition.one_bar_loop`, `repetition.varied_line` | one bar (E E G E) looped eight times vs a line that never repeats a bar |
| incoherence | `incoherence.off_key` | chromatic lead, off-chord piano clusters, bass a tritone from the root, against declared C major |
| empty | `empty.declared_silent_tracks`, `empty.all_silent` | two declared tracks that never play; three declared tracks and no notes at all |
| voice | `voice.smooth_chorale`, `voice.awkward_parallels` | four parts with common tones and steps vs parallel octaves/fifths, leaps and crossing |
| timing | `timing.quantized`, `timing.ragged` | kick/hat/bass on the grid vs fixed displacements of up to 41 ticks (about 43 ms at 120 BPM) |
| exception | ninths declared/undeclared, power riff, straight/swung declared/undeclared | intentional choices a metric would otherwise flag |

## Pinned per hand-built case

`midi_sha256` (exported MIDI), `tracks`, `notes`, `empty_tracks`, `end_tick`, `roundtrip_notes` (every sounding
track's notes and channel survive export and import), `reexport_stable` (a second export/import cycle reproduces the
first re-export byte for byte) and 29 metric values (`metric:<id>`, value with 9 decimals plus the unknown flag).
The two round-trip fields must also be 1 independently of the pins. Note: the very first export and the re-export
after import are not byte-identical (import does not reconstruct every score-only field), so the library pins note
preservation and re-export stability instead.

Engine paths (pinned): MGL compile of `tests/fixtures/mgl/compile/reference.mgl` with seed 7 (hash, tracks, notes,
source-map entries); a short synthwave song (`intro:4,verse:8,chorus:8,outro:4`, seed 288); the six evolution
mutations on `good.reference` (seed 288, substream per mutation); a section crossover of the two repetition cases;
a small evolution run (population 4, 2 generations, seed 288, pitch-72 landscape).

By reference (read, never copied or re-pinned): baseline songs `progressive_trance/2026`, `ambient/7`, `jazz/99`
against `docs/lab/engineering/benchmarks/round1-baseline.json` (hash and notes per role), and five catalog strategies against
`docs/catalog/fixtures.json`. A missing file or entry fails the check.

**Tolerance:** metric values compare with absolute tolerance 1e-9; hashes, counts and flags exactly. Debug,
Release and core-only builds produce identical values.

## Contrasts (14, not re-pinnable)

Each contrast names the metric, which case must be higher and a minimum margin on the normalized value, with the
reason taken from the construction (see the header). Margins are at most half of the effect the construction is
expected to produce. Measured margins at version 1 (from `regression_tool report`):

| Contrast | Metric | Min | Measured |
|---|---|---|---|
| repetition.block_coverage | form.repeated_block_coverage | 0.20 | 1.000 |
| repetition.novelty | development.novelty_ratio | 0.20 | 0.889 |
| repetition.pitch_repeats | pitch.repeated_ratio | 0.10 | 0.283 |
| repetition.unique_pitches | pitch.unique_count | 0.02 | 0.083 |
| incoherence.scale_fit | harmony.scale_alignment | 0.30 | 0.917 |
| incoherence.chord_fit | harmony.chord_tone_ratio | 0.30 | 0.778 |
| incoherence.dissonance | harmony.dissonance_rate | 0.05 | 0.101 |
| incoherence.chromaticism | harmony.chromaticism | 0.30 | 0.600 |
| empty.coverage | arrangement.instrumentation_coverage | 0.20 | 0.400 |
| voice.parallel_perfects | voice.parallel_perfect_rate | 0.10 | 0.267 |
| voice.crossing | voice.crossing_rate | 0.05 | 0.100 |
| voice.displacement | interval.mean_abs | 0.05 | 0.190 |
| timing.microtiming | expression.microtiming | 0.30 | 1.000 |
| timing.ensemble | groove.timing_deviation | 0.10 | 0.961 |

## Intentional exceptions (3, not re-pinnable)

- **Declared tensions** (`analysis.tensions = 2`): piano root/third/fifth/ninth over every chord. With the
  declaration `harmony.chord_tone_duration` is exactly 1 (every note is a chord tone or the declared ninth); without
  it the value is lower (0.8 at version 1).
- **Declared style**: a power-chord riff (root + fifth moving stepwise) has `voice.parallel_perfect_rate` = 1.
  `interpretMetric` reports `above` under `common_practice` and `within` under `electronic`.
- **Declared swing** (`analysis.swing = 0.666667`): the swung line (off-beat at 320 of 480 ticks) gives exactly the
  straight line's values for the swing-aware rhythm descriptors (`rhythm.onset_entropy`, `ioi_median`,
  `lhl_syncopation`, `pattern_similarity`, `metric_accent_alignment`); undeclared, `ioi_median` and
  `metric_accent_alignment` differ.

## Detecting behaviour change (selftest)

`regression_tool selftest <repo> <scratch>` checks that each of these is detected: a note moved one tick, a metric
pin off by 1e-6, a changed mutation seed, a dropped case, an extra unpinned case, a tampered pin file (copy in the
scratch directory), a malformed pin line, all contrasts with low and high swapped, and exceptions evaluated without
their declarations. The repository is never modified.

## Re-pin procedure (intended behaviour change)

1. Make the change and run `regression_tool check .`. Read every `MISMATCH` line and confirm each one is intended.
2. Run `regression_tool repin . --reason "<single-line reason naming the feature and the change>"`. This writes
   `library_v(N+1).txt` with the reason and date. It never overwrites an existing version and refuses without a
   reason (exit 2), when the target exists (exit 3), or when any contrast, exception, reference or round-trip
   property fails (exit 1).
3. Commit the new file together with the change. Older versions stay in the repository unchanged as history.

Contrasts and exceptions cannot be re-pinned away. If a metric definition changes so much that a contrast no longer
holds, the contrast must be revised in code, with its reason, in a scoped and reviewed change.

## CTest

`core.regression_library`, `core.regression_selftest`, `core.regression_repin_no_reason` (exit 2),
`core.regression_repin_empty_reason` (exit 2), `core.regression_repin_new` (writes only into the build tree),
`core.regression_repin_exists` (exit 3), `core.regression_check_missing_pins` (exit 1). Reference run: about 0.6 s
in Release and 6 s in Debug on the development machine.
