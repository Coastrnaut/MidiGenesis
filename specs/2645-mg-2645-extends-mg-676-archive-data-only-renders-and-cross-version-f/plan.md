# Implementation Plan: Check a song archive on any computer

**Branch**: `feat/g-build-prov` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A new command `midigenesis_ws check-archive FILE` reads an archive, compares every take's plain files with the kept music,
restores the archive to a temporary folder, compares every version and makes the planned versions again. New archives record
in their list of contents who wrote them (system and build) and, per take file, what it carries, changes or leaves out. The
check counts these events again. Refusals name the changed file or the two versions.

## Technical Context

**Language/Version**: C++20 in `mg_core` (no Qt); the command lives in the workspace command line, which has the project store

**Primary Dependencies**: none new; build data and history replay of MG-2609, archive and restore of MG-353/354/676

**Storage**: two optional keys in the archive's `mgarchive.json`; the format number stays 1

**Testing**: CTest `backlog.r8_372.ac01` to `ac05`, plus the existing archive, restore and backup tests

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: library function and command

**Performance Goals**: the archive kept in the repository is checked in under 30 seconds in a Release build

**Constraints**: older programs open new archives; the plain files keep their bytes; offline; the archive is never written

**Scale/Scope**: at most 64 rendered takes and 10 000 versions per branch, the existing limits

## Constitution Check

- Qt-free core, offline, deterministic: yes; only the command links the store.
- Honest evidence: "another system" is said only when the recorded and the running system differ; the report always says that
  a pass here does not prove one on another computer. Pass.
- Privacy: no computer, user or folder name is recorded. Pass.
- Full Spec Kit folder; the passed feature MG-676 stays as it is. Pass.

Checked again after the design: no violation.

## Project Structure

```text
include/midigenesis/workspace/archive_check.h      loss list and check
src/workspace/archive_check.cpp
src/workspace/archive.cpp, archive_renders.cpp     origin and loss list in new archives; refusals with names
src/workspace/archive_import.cpp                   both versions in the refusal of newer song data
src/cli_ws/ws_cli.cpp                              the command
tests/core/r6_archive/archive_check_check.cpp      ac02..ac05
tests/core/r6_archive/check_archive_cli.cmake      ac01: writer and checker are separate program runs
tests/fixtures/r6/archive/takes-01.mgarchive       three takes, written once by this build
```

**Structure Decision**: the check is a library function because its planted faults need repacked archives; the command only
prints its report.

## Complexity Tracking

None.
