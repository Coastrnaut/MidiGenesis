# Implementation Plan: Motif discovery that finds untagged repeats and leaves ostinatos out

**Branch**: `feat/w1-g023-studio-song-cli` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free analysis function finds literal repeats of 4 to 8 consecutive melody-line notes in each pitched part, first
marks back-to-back runs of three or more as ostinatos, then lists figures with two or more places outside those runs as
motifs (longest first, places already covered not counted again). A read-only studio command
`studio melody motifs [--track N]` prints the result as JSON.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core only (score types, time map, JSON); the melody line of MG-1647 (`melodyLine`, highest note
per start) is reused.
**Storage**: none (read-only)
**Testing**: mg_core_tests check `song_measure_check motifs`, registered as
`backlog.cap_0234.ac01_untagged_motif_found_ostinato_not`; studio catalogue example tests run the command examples.
**Target Platform**: Windows x64 (Linux, macOS development builds)
**Project Type**: library function plus CLI command
**Performance Goals**: a 5-minute song with 2,000 melody notes per part is searched in well under a second (hash of each
figure; O(notes x 5 lengths)).
**Constraints**: Qt-free core; no provider, network or process; deterministic bytes.
**Scale/Scope**: one function, one command, one check.

## Constitution Check

- Qt-free core (Principle I): the function lives in src/analysis (mg_core); the command in the studio CLI. Pass.
- Offline default: nothing contacts any host. Pass.
- No quality claim: the output describes notes only; the result note says so. Pass.
- Tests on planted inputs with hand-written expectations. Pass.

## Project Structure

```text
include/midigenesis/analysis/motif_discovery.h   # new
src/analysis/motif_discovery.cpp                 # new
src/cli/studio/studio_song_measure.cpp           # adds `melody motifs`
tests/analysis/song_measure_check.cpp            # adds the `motifs` case
tests/analysis/CMakeLists.txt                    # registers the test
```

**Structure Decision**: the three G023 read-only measures share one studio source file and one check program.

## Complexity Tracking

None.
