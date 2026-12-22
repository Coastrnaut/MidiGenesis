# Implementation Plan: MG-2968 View switch without a new version (additions to MG-382)

**Branch**: `feat/r7-g027-song` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2968-mg-2968-additions-mg-382-eng/spec.md`

## Summary

Test-only feature. One SQLite journey program proves, across a close and reopen, that MG-382's view switch writes
nothing and that undo/redo (MG-379), the staged three-way merge and its conflict table (MG-384/385), restore as a new
version (MG-386), history search (MG-387), candidate promotion (MG-388) and the cleanup preview (MG-389) each land on the
right branch around switches. A planted writing switch shows the record counter catches a written version.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core workspace module (existing APIs only), mg_workspace_qt (SQLite adapter) in the test

**Storage**: existing schema; real files in a temporary folder

**Testing**: CTest `workspace.switch_journey` (mg_qt_tests program `mg2968_switch_journey`)

**Target Platform**: Windows x64 of record; Linux/macOS development builds

**Project Type**: desktop application library

**Performance Goals**: well under the 300 s timeout (a few dozen versions)

**Constraints**: no product, schema or golden change; offline; read-only checks use their own read transaction (the
SQLite store allows one open transaction at a time)

**Scale/Scope**: one test program and one CMake registration

## Constitution Check

- I Native toolchains: C++ and CMake only. PASS
- II Offline, deterministic: no provider; fixed edits. PASS
- III Modular: public workspace APIs only. PASS
- IV MIDI correctness: not touched. PASS
- V Honest verification: real files, reopen, planted writing switch. PASS
- VI No unsupported claims: the GUI click path is MG-382's coverage, said so. PASS
- VII Privacy: nothing new stored. PASS
- Studio 2.0: the service stays the only durable store; nothing reaches main without the person. PASS

## Project Structure

### Documentation (this feature)

```text
specs/2968-mg-2968-additions-mg-382-eng/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/switch-journey.md
└── tasks.md
```

### Source Code (repository root)

```text
tests/workspace_qt/mg2968_switch_journey.cpp   # the journey (new)
tests/qt/CMakeLists.txt                        # registration beside MG-2447's block
```

**Structure Decision**: tests only.

## Complexity Tracking

No violations.
