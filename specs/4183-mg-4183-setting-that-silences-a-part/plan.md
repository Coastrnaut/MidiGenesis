# Implementation Plan: A setting that leaves a part without notes is named

**Branch**: `fix/sheet-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One shared check names every engine cell whose DENSITY is 0 (compile, validate, MCP `mgl_validate` and the studio's check
all call it, as they call the pickup warnings). Compile also names a cell whose engine wrote notes and whose DENSITY above 0
or ARRANGE ENERGY thinning left none. Both are notes `mgl.compile.setting_silences`: no note, byte or exit code changes.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets) | **Primary Dependencies**: mg_core (Qt-free) | **Storage**: none
**Testing**: mg_core_tests (Qt-free check program), a CMake person's-way script over `midigenesis mgl compile/validate`
**Target Platform**: Windows x64 (primary), Linux/macOS dev | **Project Type**: library + CLI
**Constraints**: offline; no MGL grammar change; MIDI bytes unchanged | **Scale/Scope**: one new note code

## Constitution Check

- Qt-free core (Principle: mg_core never links Qt): the check is in src/mgl. PASS
- Offline by default: no network. PASS
- Preserve historical fixture hashes: notes and bytes unchanged; the diagnostic registry, census and catalog gain one code
  (regenerated, recorded in the commit). PASS
- Every feature has a spec and a test on the person's way with a planted fault. PASS

## Project Structure

```text
include/midigenesis/mgl/silent_cells.h   new: energyEntry(cell, role), silencedCellDiagnostics(doc, a)
src/mgl/silent_cells.cpp                 new
src/mgl/compiler.cpp                     call the shared check beside pickupDiagnostics; compile-only check after thinning;
                                         the ENERGY entry rule through energyEntry (same values)
src/mgl/preview.cpp                      call the shared check beside pickupDiagnostics
src/mgl/diagnostic_registry.cpp          the new code (note, census sample)
src/mgl/diagnostic_census.cpp            its census sample
resources/mgl/diagnostics.json, tests/r6/mgl/diagnostics/locator-baseline.json,
tests/resources/generated/engineering/rounds/round6/mgl-diagnostic-quality.md   regenerated after the build
tests/core_standalone/setting_silences_check.cpp   new Qt-free check (modes named, rest, same, planted)
tests/cli/setting_silences.cmake          person's way: mgl compile/validate, MIDI bytes against the recorded sha
docs/mgl/README.md                        one sentence beside density_strong_beats
```

## Complexity Tracking

None.
