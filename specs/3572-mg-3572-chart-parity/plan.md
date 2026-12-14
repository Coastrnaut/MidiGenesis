# Implementation Plan: Canonical MIDI and the MG Chart parity tool

**Branch**: `feat/mg-3570-3574-chart-parity` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free decoder in `src/midi` turns any Standard MIDI file into the canonical listing `mid-canon/1` and its SHA-256;
it shares no code with the MG Chart writer (`src/mgl/chart_smf.cpp`). A Qt-free parity module in `src/mgl` reads a
manifest, compiles each effective source with `compileChart` (MG-3571), decodes both files, compares them and returns
rows plus totals. A studio command `chart parity` (new `src/cli/studio/studio_chart.cpp`) parses options, guards paths,
writes the table and reports totals and the outcome.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets)
**Primary Dependencies**: mg_core only (core/project.h readText, writeTextAtomic, sha256Hex; mgl/chart.h); the studio command uses mg_studio_cli
**Storage**: files only (manifest in, table out)
**Testing**: `core.chart_parity` (mg_core_tests chart_parity_check) written and compiled, not run (BUILD-1000)
**Target Platform**: Windows x64 primary, Linux and macOS development
**Project Type**: library + CLI command
**Performance Goals**: 400 songs in well under a minute on one core (each song is a few hundred kilobytes)
**Constraints**: Qt-free core; offline; the build never reads the delivered file; holdout paths refused
**Scale/Scope**: up to a few thousand manifest rows

## Constitution Check

- Principle I (platforms): no platform code; paths through core/fs.h. PASS
- Qt-free core: decoder and parity in mg_core folders, no Qt include. PASS
- Offline default: no network, no provider. PASS
- Determinism: canonical text is a pure function of the bytes; rows in manifest order; no unordered container feeds output. PASS
- BUILD-1000 shared registries: `studio_core.h` / `studio_commands.cpp` registration (one declaration, one call) is reported to the lead for the integration lane; the handler file is globbed. PASS (deferred registration recorded)

## Project Structure

```text
include/midigenesis/midi/smf_canon.h     # decodeCanonical, CanonListing, compareCanonical
src/midi/smf_canon.cpp                   # independent decoder (no include of mgl/chart.h)
include/midigenesis/mgl/chart_parity.h   # ManifestRow, ParityRow, ParityRun, readManifest, runParity, tableText
src/mgl/chart_parity.cpp
src/cli/studio/studio_chart.cpp          # addChartCommands(Registry&): "chart parity"
tests/mgl/chart_parity_check.cpp         # core.chart_parity
tests/mgl/CMakeLists.txt                 # registration (feature-owned test folder)
```

Lane seam (lead note 2026-12-14, group 1b `core/lanes.h`): lane handling stays in MG-3571's `toComposition`
(`src/mgl/chart_smf.cpp`); this feature reads only bytes and does not add a lane table.

## Complexity Tracking

None.
