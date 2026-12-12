# Implementation Plan: Renaming a track or section leaves realised notes unchanged

**Branch**: `feat/mg-1226-1239-workspace` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`mgl::CompileOptions` gains `CellSeedKeys cellSeedKeys = CellSeedKeys::Name` (the MG-760/MG-897 pattern: the default
keeps every output byte-identical). In src/mgl/compiler.cpp the four per-cell substream keys
(`"mgl/" + track + "/" + section` and its `/variation`, `/tension`, `/tension_shape` suffixes) are built by one helper:
`Name` -> today's text; `Position` -> `"mgl/t<trackIndex>/s<firstSectionIndex>"`. A Qt-free check compiles an inline
plan with seed 7 and compares the SMF bytes with names normalised.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (mgl parser/compiler, midi smf) · **Storage**: none ·
**Testing**: Qt-free core check `core.mgl_rename_stable` · **Target Platform**: Windows x64 (record), Linux, macOS ·
**Project Type**: Qt-free core library · **Performance Goals**: none (key text only) · **Constraints**: default output
byte-identical; mg_core Qt-free · **Scale/Scope**: one option, one helper, one check

## Constitution Check

- Deterministic local core; historical fixture hashes preserved (default `Name`). PASS
- Test-first with planted failures (name keys change notes on rename; global reseed changes other cells). PASS

## Project Structure

```text
include/midigenesis/mgl/compiler.h   CellSeedKeys, CompileOptions::cellSeedKeys, cellSeedKeysName
src/mgl/compiler.cpp                 cellKey helper used by the four substreams
tests/core_standalone/mgl_rename_stable_check.cpp, tests/generators/CMakeLists.txt (core.mgl_rename_stable)
```

## Complexity Tracking

None.
