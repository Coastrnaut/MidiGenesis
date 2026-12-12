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
