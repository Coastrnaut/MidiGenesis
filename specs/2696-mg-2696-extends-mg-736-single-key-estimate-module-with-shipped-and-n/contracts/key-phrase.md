# Contract: `studio theory key --bars A-B | --sections`

- `--bars A-B` (or one bar) adds `phrase` to the result; `--sections` adds `sections`. See the [data model](../data-model.md). All other fields stay as without them.
- Notes count when they start in the bars. Drums, percussion and channel 10 never count. The chord map is never read for the key; `--profile` and `--bass-weight` apply, `--mode` does not.
- Exit 2 `studio.usage.bars`: a range that is not a number or `A-B`, starts below 1, is reversed or ends after the last bar; `--bars` with `--sections`; either with `--batch`.
- Text forms: `C major (estimate; next A minor, 0.041 behind; accuracy not measured)`, `C major or A minor (tie; accuracy not measured)`,
  `C major (mode unresolved: no third sounds; estimate; next ...)`, `undefined: no pitched note`.
- Song card: `estimated C major or A minor (tie)`; no mismatch when a tied key equals the declared one.

## Invariance of the estimate, for every mode, profile and input

| change | effect |
|---|---|
| transpose by n semitones (chord roots too) | tonic moves by n, scores within 1e-9 |
| move notes by octaves, reorder notes, change the declared key, add drums | none |
| double all durations and starts | none on the keys, scores within 1e-9 |
| other chord map | none for notes only; the shipped mode reads the last chord's root |
