# Implementation Plan: Album cue sheet and transitions proof (MG-3107)

**Branch**: `feat/r7-g146-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A test-only proof over MG-2204's `studio album cue-sheet` and `studio album transition`. Mode `cues` of the shared G146 driver
`tests/cli/studio/album_g146/album_g146_check.cpp`, registered as `cli.studio.album_cue_cumulative`, builds a three-song album,
writes the cue sheet with `--gap 0` and the transitions `--from 1` and `--from 2` with `--wav` into the test's scratch folder,
and checks them with an in-test validator that also rejects three planted runs. No product code changes.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets) | **Primary Dependencies**: mg_core, mg_studio_cli (existing)
**Storage**: the test's scratch folder under the build tree (temporary); nothing written to the repository
**Testing**: CTest, in-process driver in mg_core_tests | **Target Platform**: Windows x64 (Linux/macOS dev)
**Project Type**: CLI test | **Performance Goals**: under 60 s per run | **Constraints**: offline, deterministic, no audio committed
**Scale/Scope**: one test, three songs

## Constitution Check

- Qt-free core: no core change. Pass.
- Offline default: the offline renderer only, no provider or download. Pass.
- No copied music: songs are written in the test. Pass.
- Evidence: test name and pass line named in quickstart. Pass.
- Metric registry: no row (decision 325). Pass.

## Project Structure

```text
tests/cli/studio/album_g146/album_g146_check.cpp   # mode cues + validator
tests/core/CMakeLists.txt                          # cues:album_cue_cumulative in the G146 foreach
tests/governance/gate_core_step/core-step-dropped-tests.tsv   # dropped row
```

**Structure Decision**: extend the G146 driver (shared helpers writeSong, makeAlbum, albumHead).

## Complexity Tracking

None.
