# Implementation Plan: Export summarises unplayed authored controls; --strict-warnings and a chart lint

**Branch**: `feat/mg-3742-3764-export` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

The chart export (`midi-export FILE.mgchart --dialect D --out F.mid`) counts the warning lines it already prints and the
reader diagnostics with one of five "unplayed control" codes, prints one summary line on standard output, and refuses with
exit 5 under `--strict-warnings` before writing anything. A new read-only `chart lint` subcommand lists the same
unplayed-control findings. The code list and the counting live in one Qt-free helper in the chart module, so the export
and the lint cannot disagree.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: mg_core chart reader (`include/midigenesis/mgl/chart_check.h` readerDiagnostics); no new dependency
**Storage**: files only (the chart in, the MIDI and optional sidecar out); the lint writes nothing
**Testing**: CTest script test `cli.chart_control_warnings` (planted charts written by the test)
**Target Platform**: Windows x64 (record), Linux and macOS (development)
**Project Type**: CLI over a Qt-free library
**Performance Goals**: no measurable change; the diagnostics are already computed by the export
**Constraints**: MIDI bytes unchanged; `--reader-check` output unchanged; offline; mg_core stays Qt-free
**Scale/Scope**: charts up to 16 MiB (the export's existing cap)

## Constitution Check

- I Native toolchains: C++ and CMake only. PASS
- II Local-first, deterministic core: helper in mg_core, no I/O, no Qt; lint JSON deterministic. PASS
- IV Verified MIDI correctness: the MIDI bytes are not changed; the test compares bytes with and without the flags. PASS
- V Proportionate verification: one CTest script on planted fixtures. PASS
- VI Honest quality: the summary reports counts only; no quality claim. PASS
- VII Provenance and privacy: no delivered song, title or chart is used; planted fixtures only. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3742-mg-3742-export-control-warnings/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/chart_check.h   # isUnplayedControlCode, UnplayedControlCount (declarations)
src/mgl/chart_diagnose.cpp              # the code list and the count
src/cli/main.cpp                        # midi-export: summary line, --strict-warnings, usage lines
src/cli/chart_identity_cli.cpp          # chart lint subcommand
tests/cli/chart_control_warnings.cmake  # planted charts, AC-1..AC-3
tests/cli/CMakeLists.txt                # registration
```

**Structure Decision**: extend the existing chart module and CLI files; no new library or target.

## Complexity Tracking

None.
