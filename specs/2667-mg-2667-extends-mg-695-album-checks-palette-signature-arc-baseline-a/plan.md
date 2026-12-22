# Implementation Plan: Graded album timbre consistency (MG-2667)

**Branch**: `feat/r7-g144-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free reading `timbreConsistency(album, scores)` in the album metrics module (mg_core) computes per-track exact,
family and distance shares of pitched parts against the palette, and an album summary. A new album-only studio command
`studio album timbre` (new file `src/cli/studio/studio_album_timbre.cpp`) reads the album revision's song versions
(the same inputs as `album check`) and prints the reading. A core test on planted compositions asserts the values and
the false positive rate 0 of 5; a CLI test covers refusals, statuses and rerun identity.

## Technical Context

**Language/Version**: C++20; CMake 3.25 test scripts

**Primary Dependencies**: mg_core album metrics (`include/midigenesis/composer/album_metrics.h`); studio command registry

**Storage**: none (read-only)

**Testing**: CTest `core.album_timbre_consistency` (mg_core_tests program), `cli.album_timbre` (cmake -P on
midigenesis_ws)

**Target Platform**: Windows x64 of record; Linux, macOS CI

**Project Type**: core library and CLI

**Performance Goals**: linear in parts; negligible

**Constraints**: offline, deterministic, mg_core Qt-free; `album check`, MG-695 outputs and autonomous records unchanged
(the new function is not called by them)

**Scale/Scope**: albums of up to dozens of tracks

## Constitution Check

- I: C++/CMake only. PASS. II: offline, deterministic, no RNG. PASS. III: album metrics module plus one CLI row. PASS.
- IV: no MIDI written. PASS. V: one core and one CLI test, planted inputs. PASS.
- VI: labelled a descriptor, never a quality score; the false positive rate is stated only on planted inputs. PASS.
- VII: synthetic songs only. PASS.

## Project Structure

```text
include/midigenesis/composer/album_metrics.h     # TrackTimbre, AlbumTimbre, timbreConsistency, timbreToJson
src/composer/album_metrics.cpp                   # the reading
src/cli/studio/studio_album_timbre.cpp           # new: studio album timbre (album-only)
src/cli/studio/studio_core.h, studio_commands.cpp # one declaration and one registration line (shared, named in the report)
tests/album/checks/album_timbre_check.cpp        # core.album_timbre_consistency
tests/core/CMakeLists.txt                        # registers the program and test
tests/r6/album_arc/album_timbre.cmake            # cli.album_timbre (reuses the arc fixtures)
tests/cli/CMakeLists.txt                         # registers cli.album_timbre
```

**Structure Decision**: follow the MG-695 layout (core check in tests/album/checks) and MG-702's CLI test folder.

## Complexity Tracking

None.
