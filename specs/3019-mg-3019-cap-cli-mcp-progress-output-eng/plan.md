# Implementation Plan: Each stage of a compose reports its progress and time

**Branch**: `feat/g-task-runs` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3019-mg-3019-cap-cli-mcp-progress-output-eng/spec.md`

## Summary

The full-song workflow (MG-375) gets one observer: it is called when a stage starts, after each batch and when the stage
ends, with counts and time. `midigenesis_ws compose --progress` prints each call as one line to the error stream and puts
the last state of each stage in the JSON report as `progress`. Without the observer nothing is counted and no clock is read.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `runFullSongWorkflow` (MG-375), the time limit (MG-1631)

**Storage**: none

**Testing**: CTest `backlog.cx016_0216.ac01_stage_progress_and_time` (library) and
`cli.compose_progress` (command line)

**Target Platform**: Windows, Linux, macOS

**Project Type**: library and command line

**Performance Goals**: none

**Constraints**: mg_core stays Qt-free; default output byte-identical

**Scale/Scope**: one struct, one callback, one flag

## Constitution Check

- **I Native toolchains**: C++ and CMake. PASS.
- **II Local-first, deterministic core**: the song does not depend on the observer; SC-003 tests it. PASS.
- **III Safe optional integrations**: offline command. PASS.
- **IV MIDI correctness**: untouched. PASS.
- **V Proportionate, honest verification**: exact counts with a counting clock, planted reports. PASS.
- **VI No unsupported claims**: times are shown, never judged. PASS.
- **VII Privacy**: track names are not in the lines; nothing leaves the machine. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3019-mg-3019-cap-cli-mcp-progress-output-eng/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- contracts/progress.md
|-- checklists/requirements.md, checklists/progress.md
`-- evidence/run.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/full_song_workflow.h   StageProgress, FullSongOptions::onStage
src/orchestration/full_song_workflow.cpp                 the calls
src/cli_ws/ws_cli.cpp                                    --progress
docs/cli/README.md                                       the flag
tests/core_standalone/stage_progress_check.cpp           library check, planted reports
tests/cli/compose_progress.cmake                         command line check
tests/task_runs.cmake                                    registration
```

**Structure Decision**: the observer sits in the workflow, so every host can use it; the text is made by the command line.
