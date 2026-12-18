# Quickstart: MG-3706 validation

Prerequisites: a Release build of the slot (`agent-ninja-release`, through the build token). All test inputs are
synthetic, under `tests/resources/analysis/range/`; nothing here reads the Lakh dataset.

## 1. Product tests

```
ctest --preset agent-ninja-release -R "^analysis\.(range_|edit_operators)" -j 8
```

Expected: all pass. They cover: operator outputs vs hand-derived notes (C0-C10), byte-identical reruns, the lead-lane
rule, term scores vs hand values (1e-12), the "no rise toward the median" sweep (SC-003), screen rule outcomes on
planted inputs (one failing rule per planted metric), builder refusals (late declaration, ineligible genre, < 3 terms,
missing field), and the migration test (funk v1, industrial v1, industrial-v2 outputs byte-identical to the pinned
goldens).

## 2. Command smoke (synthetic)

```
midigenesis studio range variants --list tests/resources/analysis/range/files.tsv --seeds 1,2,3 --genre-median 64 --out %TEMP%/mg3706v
midigenesis studio range build --declaration tests/resources/analysis/range/declaration.json --statistics tests/resources/analysis/range/statistics.json --screen tests/resources/analysis/range/screen.json --genre rnb --out %TEMP%/range-rnb.json
```

Expected: variants.tsv lists 33 rows per file; the built profile equals `tests/resources/analysis/range/range-rnb.golden.json`
byte for byte. Scoring by name (`--weights range-<genre>`) needs a pinned resource, so it is checked in the
check executables with a planted profile, and on the CLI once the first real profile is committed.

## 3. Real run (after MG-3705; outputs in MidiGenesis-tmp, only aggregates committed)

1. Commit research's declaration (before MG-3705 computes statistics).
2. Write variants of the funk 200 and the 200 fold-0 Lakh files; score them with `studio metrics batch` (MG-3703).
3. `studio range screen` → commit the screen record; `studio range build` → commit the profile and its manifest entry.
4. Hand the profile sha256 to MG-3707.
