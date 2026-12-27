# Implementation Plan: A script run says what stays

**Branch**: `feat/mg-4802-paid-answers-kept` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4811-mg-4811-run-names-what-stays/spec.md`

## Summary

`execute` in `studio_script.cpp` compares the newest version of every branch before and after each line. The answers for a refused line and for a failed transcript write are built from that. `Invocation::checkOutputPlace` also tries whether an existing file can be replaced, and `studio run` uses it with its trial file. The general text of a failed output file no longer speaks about the song.

## Technical Context

**Language/Version**: C++20, Qt-free

**Primary Dependencies**: `studio_core`, `WorkspaceService`, `platform`

**Storage**: the song project; no new data

**Testing**: the check program of `studio run` (in-memory songs, files in its own work folder)

**Target Platform**: Windows x64 of record; Linux and macOS development builds

**Project Type**: command line program

**Performance Goals**: two readings of the branch list per line, no song content is read

**Constraints**: error codes, exit codes and transcript format unchanged; the trial never changes an existing file

**Scale/Scope**: five source files, one test program

## Constitution Check

- I Native toolchains: the Windows part is behind a platform function; Windows stays of record. Pass.
- II Local-first, offline, deterministic core: no Qt, no connection; the transcript's bytes are unchanged. Pass.
- V Proportionate, honest verification: one test per story, a planted fault for each. Pass.
- Studio 2.0 durable composition: the person learns what is stored; nothing is undone behind their back. Pass.

Re-checked after the design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/4811-mg-4811-run-names-what-stays/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/texts.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/core/platform.h      # checkReplaceable
src/platform/platform_windows.cpp
src/platform/platform_posix.cpp
src/cli/studio/studio_core.h/.cpp        # checkOutputPlace, writeOutput's text
src/cli/studio/studio_script.cpp         # kept lines, both answers
tests/cli/studio/script/studio_script_core_check.cpp  # modes "stays" and "place"
tests/core/CMakeLists.txt
```

**Structure Decision**: existing files only; two new modes of the existing check program.

## Complexity Tracking

None.
