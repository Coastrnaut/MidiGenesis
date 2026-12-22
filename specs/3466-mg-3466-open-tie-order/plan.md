# Implementation Plan: Sorts with real ties get a stated order

**Branch**: `feat/g-runs-export` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Seven sorts in mg_core get a stated order (research R1): three become `std::stable_sort` with a note why the input order is
right (reversed motif, lab top voice, semantic descriptor), four get a completed key (originality rows; suite notes;
round-trip sections and chord pieces). The pure helpers that hold three of them become named, declared functions so a test
can plant 40 ties straight into the code the product runs: `albumMotifRetrograde` (album_motif_map.h), `labTopVoice`
(lab_commands.h) and `suiteNotesInOrder` (transform_suite.h). The other four are reached through their public functions
(`semanticDescriptor`, `roundtripProjection` twice, `originalityScreenJson`). The seven open-tie rows of
tests/core_standalone/order_sites.tsv are replaced by closed rows. One new core test program (`tie_order_check`, mg_core
only, every preset) holds seven modes.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: mg_core only (analysis, evolution, generators, mgl)

**Storage**: none

**Testing**: CTest, `mg_core_tests tie_order_check <mode>` (backlog.mg3466.*), plus core.unspecified_order (the order-site scan)
and the existing goldens of the touched areas

**Target Platform**: Windows x64 (record), Linux, macOS (the same test in each CI job)

**Project Type**: core library

**Performance Goals**: stable_sort on lists of at most a few thousand notes; no measurable cost

**Constraints**: Qt-free core; outputs byte-identical unless a sort really had ties

**Scale/Scope**: 6 source files, 3 headers, 1 test program, 1 review list

## Constitution Check

- II Offline deterministic: the change removes platform-dependent order. PASS
- V Proportionate verification: planted 40-tie inputs against an independent statement of the order. PASS
- Qt-free core: all changes in mg_core. PASS

## Project Structure

```text
src/analysis/album/album_motif_map.cpp, include/midigenesis/analysis/album_motif_map.h   # albumMotifRetrograde (stable)
src/analysis/originality_screen.cpp                                                     # rows: + sourceIndex, refLine
src/analysis/transform_suite.cpp, include/midigenesis/analysis/transform_suite.h         # suiteNotesInOrder: off, pitch, dur, vel
src/evolution/lab_commands.cpp, include/midigenesis/evolution/lab_commands.h             # labTopVoice (stable)
src/generators/semantic_diversity.cpp                                                   # stable
src/mgl/decompiler.cpp                                                                  # sections and chords: every field
tests/core_standalone/order_sites.tsv                                                   # seven rows closed
tests/core_standalone/tie_order_check.cpp, tests/core/CMakeLists.txt                     # backlog.mg3466.*
```

## Complexity Tracking

None.
