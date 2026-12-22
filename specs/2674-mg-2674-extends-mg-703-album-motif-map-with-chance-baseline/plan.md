# Implementation Plan: Album motif map exact sites (MG-2674)

**Branch**: `feat/r7-g144-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Test-only: a new mg_core_tests program `album_motif_exact_check` builds two synthetic compositions (default time map,
4/4, the fixture ppq), plants the MG-703 test motif (tests/r6/autonomy/album_motif/album_motif_fixture.h) at bars 2, 6
(+5) and 10 (-3) on a track "plant", runs `mg::analysis::albumMotifMap` with default options, and asserts the exact
sites, the classification, the no-op song, the expected count and band, and the repeat artifact. No product source
changes; MG-703's golden and tests are untouched.

## Technical Context

**Language/Version**: C++20 test program in mg_core_tests (Qt-free)

**Primary Dependencies**: `include/midigenesis/analysis/album_motif_map.h`; the MG-703 fixture header

**Storage**: none

**Testing**: CTest `core.album_motif_map_exact_sites`

**Target Platform**: every preset including the Qt-free core build

**Project Type**: test addition

**Performance Goals**: under 60 s (1,000 draws over 2 short songs)

**Constraints**: synthetic notes only; deterministic

**Scale/Scope**: one test file, one registration

## Constitution Check

- I-VII: no product change, no network, synthetic inputs, honest assertions (measurements against chance, not quality).
  PASS.

## Project Structure

```text
tests/r6/autonomy/album_motif/album_motif_exact_check.cpp   # new
tests/core/CMakeLists.txt                                  # registers program and test beside MG-703's
tests/r6/autonomy/album_motif/README.md                    # lists the new test
```

## Complexity Tracking

None.
