# Implementation Plan: A dry run refuses an output folder that holds a real run

**Branch**: `feat/mg-5356-dry-run-refuses-real-out` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

**Input**: `specs/5356-mg-5356-dry-run-refuses-real-out/spec.md`; builds on MG-5229 (the first folder check) and MG-4538 (practice marks).

## Summary

`mg_evidence run` looks for the records of a registered run in both of its folders before it clears or fills one for a dry run. `real_validation` uses the folder check of
MG-5229 for every dry run, before anything can be written, and knows practice records. The factory gets a test only.

## Technical Context

**Language/Version**: C++20; Qt 6 in `real_validation` only.
**Primary Dependencies**: none new.
**Storage**: files in the output folder; they are only read before a refusal.
**Testing**: CTest `evidence.status_guard_single`, `test_real_validation_authz`, `test_real_validation_cli`, `backlog.mg_4810.pause_names_songs_sent`.
**Target Platform**: Windows x64 of record; Linux and macOS through the same code.
**Project Type**: command line tools.
**Performance Goals**: none; at most a dozen small file reads before a dry run.
**Constraints**: registered and real runs stay as they are; `scripts/experiments` isn't touched; `real_validation` runs only inside CTest.
**Scale/Scope**: 2 source files, about 85 lines; tests about 190 lines.

## Constitution Check

| Principle | Check |
|---|---|
| I. Native toolchains | C++ only. Pass. |
| II. Local-first, Qt-free core | nothing in `mg_core` changes; no connection. Pass. |
| III. Safe optional integrations | a dry run still sends nothing. Pass. |
| IV. MIDI correctness | not touched. Pass. |
| V. Proportionate verification | cases in four existing test programs, written first. Pass. |
| VI. Honest claims | recorded results can no longer be lost to a dry run. Pass. |
| VII. Privacy | the refusal names the folder and the file, never their contents. Pass. |

Checked again after the design below: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/5356-mg-5356-dry-run-refuses-real-out/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/dry-run-folder.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/evidence/run.cpp                              # the check before the folder is cleared
tests/tools/real_validation.cpp                     # dryRunFolderGate for every dry run; the mark in production's plan
tests/evidence/status_guard/test_status_guard.cpp   # more checks in the case single
tests/qt/test_real_validation_authz.cpp
tests/qt/test_real_validation_cli.cpp               # the Claude Code backend with an API-key variable
tests/cli/factory/test_factory_songs_sent_before.cpp
```

**Structure Decision**: no new file and no new test registration.

## Complexity Tracking

None.
