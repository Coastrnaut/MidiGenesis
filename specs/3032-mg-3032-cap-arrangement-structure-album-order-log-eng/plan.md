# Implementation Plan: The album run's decision log names its run and songs (MG-3032)

**Branch**: `feat/r7-g145-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3032-mg-3032-cap-arrangement-structure-album-order-log-eng/spec.md`

## Summary

A core contract test runs the clean-4 album through the MG-768 album loop on a memory workspace with a decision log,
reads the album session's records of the run back, checks that they name the run and the album's track ids in album
order and that the hash chain is intact, and rejects four planted copies of the log. No product change.

## Technical Context

**Language/Version**: C++20 (mg_core_tests program)

**Primary Dependencies**: mg_core (AutonomousAlbum, DecisionLog, verifyDecisionChain); tests/r6/autonomy/album/album_loop_common.h

**Storage**: memory workspace (the MG-758 test World)

**Testing**: CTest `core.album_order_log`

**Target Platform**: Windows x64 (record), Linux, macOS CI

**Project Type**: core contract test

**Performance Goals**: under 5 minutes (TIMEOUT 300, like core.r6_auto_album_locality)

**Constraints**: offline provider, no Qt, no file writes, 0 USD

**Scale/Scope**: 1 album of 4 tracks, 2 runs

## Constitution Check

- Qt-free core: the test links mg_core only. PASS
- Offline: offline provider. PASS
- Proportionate verification: one test, four planted logs. PASS

Post-design: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3032-mg-3032-cap-arrangement-structure-album-order-log-eng/ spec.md plan.md research.md data-model.md quickstart.md contracts/ checklists/ tasks.md
```

### Source Code (repository root)

```text
tests/r6/autonomy/album/album_order_log_check.cpp   # new
tests/core/CMakeLists.txt                           # registration beside core.r6_auto_album_locality
```

**Structure Decision**: beside the MG-768 album loop tests, reusing AlbumWorld and loadAlbum.

## Complexity Tracking

None.
