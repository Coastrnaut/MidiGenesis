# Implementation Plan: A changed album bible field changes the controls of exactly the tracks it targets (MG-2985)

**Branch**: `feat/r7-g145-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2985-mg-2985-cap-arrangement-structure-cli-album-output-eng/spec.md`

## Summary

A CLI contract test plans albums with `studio album create --title T --keys K --tracks N` in fresh projects, reads each
`track_list`, and proves that changing bible key 2 changes the key of t2 and t5 only, with every other control equal;
planted lists are rejected by the same comparison. No product change.

## Technical Context

**Language/Version**: CMake script mode (3.25+)

**Primary Dependencies**: `midigenesis_ws` (`import`, `studio album create`), fixture tests/fixtures/r6/main/songs/main-01.mgl

**Storage**: temporary project folders in WORK

**Testing**: CTest `cli.album_bible_track_controls`

**Target Platform**: Windows x64 (record), Linux, macOS CI

**Project Type**: CLI contract test

**Performance Goals**: seconds (TIMEOUT 300)

**Constraints**: offline, 0 USD, no product change

**Scale/Scope**: 3 projects, up to 5 planned tracks

## Constitution Check

- Offline: no provider. PASS
- Proportionate verification: one test, two planted lists. PASS

Post-design: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2985-mg-2985-cap-arrangement-structure-cli-album-output-eng/ spec.md plan.md research.md data-model.md quickstart.md contracts/ checklists/ tasks.md
```

### Source Code (repository root)

```text
tests/cli/studio/album_export/album_bible_track_controls.cmake   # new
tests/cli/CMakeLists.txt                                         # registration beside cli.album_export_contracts
```

**Structure Decision**: beside the MG-691/MG-2664 album command tests.

## Complexity Tracking

None.
