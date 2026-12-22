# Implementation Plan: MG-2276 SMF writer length report and untouched event streams

**Branch**: `feat/r7-g091-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2276-mg-2276-extends-mg-015-midi-smf-writer/spec.md`

## Summary

Two small Qt-free additions to the passed MG-015 SMF writer. (1) An opt-in length report: `BundleOptions::lengthReport`
(CLI `midigenesis export --length-report`) fills `ExportDropReport::length`, written to export_report.json as "length"
only when set, from the song (arranged bars) and the written full_composition.mid (sounded span, end-of-track tick).
(2) `midi::compareEventStreams(before, after)` lists the streams that differ between two written SMF files and
`midi::untouchedStreamChanges(diff, touched)` lists the ones that changed though not touched.

## Technical Context

**Language/Version**: C++20 (MSVC primary, GCC/Clang CI)

**Primary Dependencies**: mg_core only (no Qt, no network)

**Storage**: files written by the export bundle (export_report.json)

**Testing**: CTest; drivers in mg_core_tests (`mg_test_program`), tests `backlog.r8_003.ac01` and `backlog.r8_003.ac02`

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: library + CLI

**Performance Goals**: linear in the number of events; no measurable change to export time

**Constraints**: default output byte-identical; deterministic; Qt-free core

**Scale/Scope**: about 200 lines of product code and two test drivers

## Constitution Check

- I Native toolchains: CMake/MSVC only. PASS.
- II Local-first, deterministic core: no network, no clock in the report. PASS.
- IV Verified MIDI correctness: the length block is read from the written file; the stream check verifies writer
  isolation. PASS.
- V Proportionate verification: two targeted tests with planted faults. PASS.
- VII Provenance/licence: no change. PASS.
- Historical bytes: the option is off by default, so every existing golden stays. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2276-mg-2276-extends-mg-015-midi-smf-writer/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/length-report.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/midi/smf_streams.h      # new: StreamChange, compareEventStreams, untouchedStreamChanges
src/midi/smf_streams.cpp                    # new
include/midigenesis/export/package.h        # BundleOptions::lengthReport, ExportDropReport::length, lengthReport()
src/export/package.cpp                      # fills and writes "length" when set
src/cli/main.cpp                            # export --length-report, export_length line
tests/core_standalone/mg2276_length_report_check.cpp
tests/core_standalone/mg2276_stream_diff_check.cpp
tests/export/export_owner_register.cmake or tests/core/CMakeLists.txt  # registration
```

**Structure Decision**: core code in the existing midi and export modules; sources are globbed, so a reconfigure picks
up the new file.

## Complexity Tracking

None.
