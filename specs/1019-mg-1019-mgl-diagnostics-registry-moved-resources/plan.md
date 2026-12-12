# Implementation Plan: MGL diagnostics registry moved to resources/mgl (MG-1019)

**Branch**: `round8/mg-1018-1022-resources` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1019-mg-1019-mgl-diagnostics-registry-moved-resources/spec.md`

## Summary

`git mv` the generated registry to `resources/mgl/diagnostics.json` and move its `text eol=lf` rule in
`.gitattributes`. MG-1018's module learns kind `mgl.diagnostics` and mode `data` (validated, not embedded, not
installed); the manifest gets the row. `governance.r6_mgl_diag_registry_fresh` (tests/r6/mgl/diagnostics/fresh_check.cpp)
reads and writes the new path, also compares the manifest row digest with the generated text, and `--write` prints the
digest. `mg::analysis::corpus::kRegistryFile` and the CLI schema text point at the new path; the taxonomy validates the
registry shape (`corpus.registry`, mapped by the CLI to `studio.validation.corpus.registry`, exit 5). The CLI explain
test and comments follow. A CMake test plants three malformed registries.

## Technical Context

**Language/Version**: C++20 (mg_core analysis, test programs), CMake scripts.
**Primary Dependencies**: mg_core `Json`, existing corpus loader; MG-1018 `cmake/MidiGenesisResources.cmake`.
**Storage**: `resources/mgl/diagnostics.json` (LF), `resources/MANIFEST.json` row.
**Testing**: `governance.r6_mgl_diag_registry_fresh` (extended with the manifest digest and a planted stale digest),
new `cli.r8_corpus_registry_refusal` (3 planted malformed registries + the canonical one, through `midigenesis_ws
studio corpus taxonomy` on the r7 corpus fixture), `cli.r6_mgl_diagnostics_explain` (path), `core.r7_linux_build_part1`
(pinned reference.mgl SMF digest, AC02 positive), `governance.r6_mgl_grammar_fresh` (unchanged).
**Target Platform**: Windows x64 primary; portable.
**Project Type**: data move plus small loader validation.
**Constraints**: Qt-free core; registry bytes unchanged; no help capture or run record rewritten; no holdout access.
**Scale/Scope**: 1 file moved, about 8 edits.

## Constitution Check

Principles I, II (Qt-free, offline), V (planted negatives), VI (no silent empty taxonomy), VII (records preserved):
PASS. Post-design: PASS.

## Project Structure

```text
resources/mgl/diagnostics.json                    # git mv
resources/MANIFEST.json                           # row mgl.diagnostics (mode data)
.gitattributes                                    # rule follows the file
cmake/MidiGenesisResources.cmake                  # kind mgl.diagnostics, mode data
include/midigenesis/analysis/corpus.h             # kRegistryFile
src/analysis/corpus_taxonomy.cpp                  # registry shape check (corpus.registry)
src/cli/studio_corpus.cpp                         # schema description
scripts/experiments/corpus.py                     # REGISTRY_FILE constant
include/midigenesis/mgl/diagnostic_registry.h, tests/core/CMakeLists.txt   # comments
tests/r6/mgl/diagnostics/fresh_check.cpp          # path, manifest digest, planted stale digest
tests/r6/mgl/cli/mgl_diagnostics.cmake            # path
tests/r7/corpus/registry_refusal.cmake (new; copies tests/fixtures/r7/corpus/planted to WORK, never names the
                                                  # source list, so governance.r7_corpus_single_reader needs no change),
tests/cli/CMakeLists.txt                          # registers cli.r8_corpus_registry_refusal beside cli.r7_corpus
tests/governance/dispositions.json                # row for any new governance test (the new test is cli.*: none)
```

## Complexity Tracking

None.
