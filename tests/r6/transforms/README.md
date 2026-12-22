# Planted-transform set (MG-675, R6-018)

What this is: the golden planted-transform set of the one planting library.
How to run it: nothing to run here; the transform suite test compares against it (run with `ctest --preset
windows-msvc-release`).

Golden planted set of the one planting library of Round 6 (`include/midigenesis/analysis/transform_suite.h`,
`src/analysis/transform_suite.cpp`): for each of the 24 frozen R6-004 songs (`tests/fixtures/r6/main/songs`, compiled
with seed 20261203, LLM-written plans per the MG-659 fixture README), the 7 transforms x 4 size levels with the frozen
seeds of `tests/fixtures/r6/main/planted-transform-seeds.json` (all levels of one song and transform share its seed).

- `labels/main-NN.json`: schema `midigenesis.r6.planted_set.v1`; `plantings` holds 28 entries in seed-list transform
  order and levels 1..4, each a label document (`midigenesis.r6.planted_labels.v1`) or a refusal with its error code.
- Field reference, units and the frozen parameter grid (the E04 grid):
  `specs/675-mg-675-planted-transform-suite/contracts/planted-labels.md` (JSON Schema beside it).
- Labels come from construction only; no detector or metric is called. The output songs are not stored: each label
  pins its output by `output_sha256` and the library regenerates it byte for byte.

CTest `core.r6_transform_suite` regenerates the whole set, checks byte-identical reruns, verifies every label against
its notes and compares with these files. After an intended change of the grid or algorithm, bump
`kTransformSuiteVersion` and regenerate:

```text
<build>/Release/mg_core_tests.exe r6_transform_suite_check tests/fixtures tests/r6/transforms/labels --write
```

Add `--midi-out <dir>` to also write every planted song as a Standard MIDI File (for experiment runs; not committed).

## How often the detectors are right (MG-2644)

`detector-rates.json` (schema `mg.planted_rates/1`) counts, for the two motif detectors of the product, how often a planted
copy is found (recall) and how often something is reported where nothing was planted (false positives: the same place in the
untouched song, and another passage in the planted song). Every rate has its counts and a 95% interval; 0 cases give null.

| Kind of copy | Top voice, recall | All voices, recall | False, untouched song | False, other passage |
| --- | --- | --- | --- | --- |
| transpose, augment | 96 of 96 | 96 of 96 | 0 | 0 |
| re_rhythm | 96 of 96 | 96 of 96 | 0 | 4 of 96 |
| ornament (2 refused) | 94 of 94 | 94 of 94 | 0 | 0 |
| inner_voice | 0 of 96 | 96 of 96 | 0 | 0 |
| reharmonise | 94 of 96 | 94 of 96 | 4 of 96 | 0 |
| fragment | 96 of 96 | 96 of 96 | 40 of 96 | 15 of 96 |

A short fragment is often in the song already, so its false-positive rate is high. `findings` gives the share of all findings
that hold under a rule that reads only notes and chords, for two halves of the songs. `not_established` lists what the
numbers do not show. The test `backlog.r8_371.ac01` makes the report again and compares it. After an intended change of a detector:

```text
<build>/Release/mg_core_tests.exe planted_rates_check rates tests/fixtures tests/r6/transforms --write
```
