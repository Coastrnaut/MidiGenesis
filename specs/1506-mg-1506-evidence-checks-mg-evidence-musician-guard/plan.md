# Implementation Plan: Read-only check of song lists and split bundles

**Branch**: `feat/b1000-evidence-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`mg_evidence kit verify` (MG-1044) learns a second list format and one new option for a bundle folder, and leaves everything with a sealed name alone.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `kit/records` (MG-1044), `bundle.h`, `zipstore.h`
**Storage**: read-only; a split bundle is joined in memory only
**Testing**: three modes of `tests/evidence/kit/records.cmake` | **Target Platform**: Windows x64; Linux and macOS CI
**Constraints**: results of today's calls stay the same apart from `skipped`; no regular expressions

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++ and CMake only |
| II Local-first, offline, deterministic | Pass: no connection, same input gives same output |
| III, IV | n/a |
| V Test-first, evidence-backed | Pass: planted cases first; written, run deferred to the final test run |
| VI Honest quality claims | Pass: a fault is never hidden, skipped entries are counted |
| VII Provenance, privacy, licence | Pass: no recorded file is changed |

Post-design re-check: unchanged (pass).

## Design

1. `hasSealedName(path)`: one part of the path contains "holdout", letter case ignored. Arguments are checked first. Rows
   and folder entries with such a name are counted and left out; a folder with such a name is not entered.
2. `readList(file)`: a `SHA256SUMS` file has `<hash>  <path>` per line; every other file is a CSV. The three-column index of
   today goes through `readIndex` as before; another header needs the columns `path` and `sha256`. A row without a size
   has no size check.
3. The comparison of rows with files stays one function, used by all list forms.
4. `--bundle DIR` in its own file `bundle_parts.cpp`: read the parts list line by line into `whole` and `part` rows; compare
   the folder's part files with it; add the bytes of each part to one text; compare its hash and size with `whole`; then
   hand the bytes to a new function `bundleVerifyBytes` of `bundle.cpp`, which is today's check without the file reading.
5. `bundle.zip.sha256` and `bundle-manifest.json` beside the bundle are compared with the bundle.

## Project Structure

```text
tools/evidence/bundle.h, bundle.cpp                 # + bundleVerifyBytes
tools/evidence/kit/records/integrity.cpp            # kit verify: list forms, sealed names, --bundle
tools/evidence/kit/records/bundle_parts.h, .cpp     # new, the folder of a split bundle
tools/evidence/refusals.h, refusals.cpp             # + hasSealedName
tools/evidence/CMakeLists.txt                       # + the file
tests/evidence/kit/records.cmake, tests/evidence/CMakeLists.txt   # + three modes
tests/evidence/kit/records/plant_bundle.cpp         # new, writes the planted bundle folders
tests/test-audit.tsv                                # + three rows
```

**Structure Decision**: formats in [contracts/kit-verify.md](contracts/kit-verify.md); no data-model.md.

## Complexity Tracking

None.
