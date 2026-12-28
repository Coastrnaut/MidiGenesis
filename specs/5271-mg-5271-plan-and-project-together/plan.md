# Implementation Plan: The plan and the project of a change are saved together

**Branch**: `platform/macos-arm64` | **Date**: 2026-12-28 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5271-mg-5271-plan-and-project-together/spec.md`

## Summary

A small core module saves the two files. It first stores a note beside the project with the whole new project in it, then
replaces the plan, then the project, then removes the note. If a replacement fails, it puts the plan back. If the program is
stopped, the note is what the next command finishes the save from. `mgl patch`, `mgl fill` and `mgl revision` use it.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: none new; the existing atomic writer and the existing lock between programs
**Storage**: one hidden file beside the project while a save is under way
**Testing**: a core check that stops a child program at each step and also kills the real command; a CMake script for the messages
**Target Platform**: Windows x64, Linux x64, macOS arm64
**Project Type**: desktop program with a Qt-free core
**Performance Goals**: one more durable write of the project's size per save; nothing for reading commands but a look for the note
**Constraints**: same bytes, answer and exit code when nothing fails (FR-009); no new platform code
**Scale/Scope**: one new module, one changed command file, one new check, one new script, a paragraph in the guide

## Constitution Check

| Principle | Holds because |
|---|---|
| I Native toolchains, Windows byte-identical | no platform code; both files keep their bytes |
| II Offline core without Qt | core code only |
| III Separate modules | the module knows files and fingerprints, nothing of music |
| IV Verified correctness | a stop at every step, and a kill of the real program |
| V, VI Honest verification | red first on the unchanged program; no planted fault |
| VII Privacy | the note holds only what the project and its place hold; it is readable for the owner only and is removed at the end; no network |

No violation. Checked again after the design: the same.

## Project Structure

```text
include/midigenesis/core/plan_project_pair.h             new: the three functions
src/core/plan_project_pair.cpp                           new
src/cli/mgl_cli.cpp                                      patch, fill, revision
tests/core_standalone/mg5271_pair_check.cpp              new: core.mg5271_pair, core.mg5271_killed_command
tests/cli/mgl/mg5271_failed_save.cmake                   new: cli.mg5271_failed_save
docs/mgl/README.md                                       what holds after a failure or a stop
```

**Structure Decision**: a module of its own, because two commands need the same steps and the check has to stop between them.

## Complexity Tracking

Nothing to justify.
