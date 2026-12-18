# Implementation Plan: No-LLM conformance companion (MG-3674)

**Branch**: `feat/mg-3673-factory-next` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

This feature adds two pieces of product code and two commands:

- A deterministic fixture generator in the Qt-free core.
- A runner in the Qt-free core that feeds each fixture chart through the product's own reader, expansion, check,
  extract/write and MIDI export, and records what the product reported.
- The CLI commands `midigenesis nollm generate` and `midigenesis nollm run`.

Nothing in engineering code states an expected effect. Research owns the expected outcomes and the adjudicator
(decision 209).

## Technical Context

- **Language**: C++20 (MSVC, GCC, Clang); CMake presets.
- **Dependencies**: mg_core only (chart reader and writer, chart check, json, sha256, splitmix64). No Qt and no network.
- **Storage**: plain files in an empty output folder (chart `.chart` files, `manifest.json`, `run.json`, `midi/*.mid`,
  `edits/*.chart`).
- **Testing**: CTest `core.nollm` (mg_core_tests) and `cli.nollm` (a CMake script).
- **Scale**: count 1..5000 charts. Each chart is a few KiB, so a 5000-chart run takes seconds to minutes.
- **Constraints**:
  - Byte-reproducible output: no clock, no locale, no hash-map iteration order. std::map and a stable sort only.
  - LF line endings.

## Constitution Check

| Principle | Status |
|---|---|
| Qt-free core (mg_core never links Qt) | Generator and runner live in src/mgl; the CLI is in the midigenesis executable. Pass |
| Offline default, no outbound connections | No provider and no network. Pass |
| C++ tooling, no new Python | All logic is C++. scripts/experiments is not touched. Pass |
| No copied music or corpora | Charts are synthetic and titled "Fixture NNNN". No private folder is read. Pass |
| Preserve fixture hashes; version changes explicit | Generator id and version, plus the generator sha256, are in the manifest. A pinned-hash test catches drift. Pass |
| Spec Kit for MG ids | Full workflow in this folder. Pass |

## Project Structure

```text
include/midigenesis/mgl/nollm.h   catalogue, generateFixtures, runFixtures, forbidden-key list
src/mgl/nollm.cpp                 generator + runner (pure, in-memory)
src/cli/nollm_cli.cpp             file I/O, folder guards, refusals, exit codes
src/cli/main.cpp                  dispatch "nollm"
src/CMakeLists.txt                add the two sources
tests/core/test_nollm.cpp         core.nollm
tests/core/CMakeLists.txt         registration
tests/cli/nollm.cmake             cli.nollm
tests/cli/CMakeLists.txt          registration
docs/cli/README.md                command section
```

## Design Decisions

See research.md.

1. The generator is pure. It returns the chart texts and the manifest as values, so the core tests need no
   filesystem. The CLI writes the files.
2. The runner is pure over (manifest, chart texts, outcome hash). It returns run.json plus the export bytes by file
   name. The CLI checks the digests and writes the files.
3. The product report is recorded verbatim:
   - checkJson output for the check;
   - the compile error code, or the SMF sha256 and byte count;
   - extract and write results (code and message, or the written chart's sha256 and the product's note counts).
   A stage that did not run is the string `no product report`.
4. Each edit plan is applied by extract (preserve) → change the notes → write. Plans name notes by a 1-based index.
   The runner maps an index to `((k-1) mod n)+1` over the extracted n notes. This mapping is documented in the
   contract and recorded in the row.

## Complexity Tracking

None.
