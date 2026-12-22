# Implementation Plan: MG-3021 Seam edit preview

**Branch**: `feat/g-runs-3` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free module `arrange/seam_preview` (mg_core) builds the four takes of one seam from a copy of the song
(`seamEditPreview`), cuts audition copies (`auditionCopy`), reports the changes (`seamPreviewToJson`, schema
`midigenesis.seam_preview/1`) and checks a preview against its song (`checkSeamPreview`, the oracle of FR-009). A
command `midigenesis seam-preview` (src/cli/seam_preview_cli.cpp, dispatched from src/cli/main.cpp) writes the takes.
Test `core.seam_edit_preview`: the core check (tests/core_standalone/seam_preview_check.cpp) proves the rules and the
five planted refusals and writes the planted song; with the CLI target, tests/cli/seam_preview.cmake then runs the
command on it.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (score, time, region locks, SMF writer)
**Storage**: files in a new or empty output folder | **Testing**: CTest `core.seam_edit_preview`
**Target Platform**: Windows, Linux, macOS | **Project Type**: library + CLI command
**Performance Goals**: under 1 s for a 200-bar song | **Constraints**: Qt-free, offline, read-only on the song, no
overwrite, no seam metric (held-out guard) | **Scale/Scope**: 1 header, 1 source, 1 CLI file, 1 check, 1 cmake script

## Constitution Check

Qt-free core: the module is in `arrange` (mg_core) and includes no Qt. Offline: no provider. No artist imitation, no
copied material: the rules are generic transition devices (approach note, crescendo, snare fill). Held-out guard: the
module never reads `analysis/seam_metrics`. No new GUI, so no IA entries. Pass (pre and post design).

## Project Structure

```text
include/midigenesis/arrange/seam_preview.h
src/arrange/seam_preview.cpp
src/cli/seam_preview_cli.cpp        + src/CMakeLists.txt (midigenesis sources) + src/cli/main.cpp (dispatch, usage)
tests/core_standalone/seam_preview_check.cpp
tests/cli/seam_preview.cmake
tests/arrangement.cmake             registration of core.seam_edit_preview
tests/resources/generated/reference/interfaces/interface-index.json   regenerated (new command and schema)
```

## Complexity Tracking

None.
