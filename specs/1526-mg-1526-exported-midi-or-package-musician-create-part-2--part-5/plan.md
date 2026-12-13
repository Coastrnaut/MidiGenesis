# Implementation Plan: Export, import and export again gives the same file

**Branch**: `feat/b1000-export-2` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A test exports, imports and exports again and compares bytes. The writer and the reader stay as they are unless the test shows a difference.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: none

**Testing**: CTest: `backlog.cap_0173.ac05_export_import_reexport_identical`; written and compiled, not run in this build phase

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with command lines

**Performance Goals**: not measurable beside an export

**Constraints**: no exported byte changes

**Scale/Scope**: songs up to the limits of the MIDI reader

## Constitution Check

- I (native toolchains, Qt-free core): the code is in the Qt-free core. Pass.
- II (offline, deterministic): no network; the same input gives the same bytes. Pass.
- III, IV (modules, MIDI correctness): the test covers the rules of the writer and the reader together. Pass.
- V (test first): `backlog.cap_0173.ac05_export_import_reexport_identical`, with planted faults; running is left to the final test run. Pass.
- VI (honest results): what is lost is listed. Pass.
- VII (privacy, provenance): nothing personal is in the files. Pass.

Re-checked after design: no violation.
