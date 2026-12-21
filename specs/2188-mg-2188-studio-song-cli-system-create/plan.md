# Implementation Plan: After a local repair the global checks run again on the whole song

**Branch**: `feat/g-task-runs` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2188-mg-2188-studio-song-cli-system-create/spec.md`

## Summary

The loop of MG-758 already runs every hard check on each repaired song and refuses a repair that breaks one. The missing
part is a proof through the command line with a break outside the repaired bars and with "only the repaired span" planted.
No product code changes. A script runs `studio auto run` on three authored offline cases, reads `studio auto log`, and
judges the log; the same judge must reject three planted logs.

## Technical Context

**Language/Version**: CMake script mode; no C++ change

**Primary Dependencies**: `studio auto run`, `studio auto log` (MG-767), the loop's re-check (MG-758)

**Storage**: a throwaway project in the test's work folder

**Testing**: CTest `backlog.cap_0550.ac01_re_check_whole_song_after_local_repa`

**Target Platform**: every platform that builds the workspace command line

**Project Type**: test

**Performance Goals**: none

**Constraints**: mock provider with authored replies; no model, no network

**Scale/Scope**: one script, three case files, one registration

## Constitution Check

- **I Native toolchains**: CMake script, existing executable. PASS.
- **II Local-first, deterministic core**: mg_core untouched; fixed seed and clock. PASS.
- **III Safe optional integrations**: mock provider only. PASS.
- **IV MIDI correctness**: no export change. PASS.
- **V Proportionate, honest verification**: the same judge reads real and planted logs. PASS.
- **VI No unsupported claims**: the plan says that the behaviour is MG-758's. PASS.
- **VII Privacy**: authored fixtures only. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2188-mg-2188-studio-song-cli-system-create/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- checklists/requirements.md, checklists/recheck.md
`-- evidence/run.md
```

### Source Code (repository root)

```text
tests/orchestration/recheck/whole_song_recheck.cmake       runs, judge, planted logs
tests/orchestration/recheck/whole_song/*.json              other_place, whole_song_field, harmless
tests/task_runs.cmake                                      registration
```

**Structure Decision**: beside the other re-check tests; the registration file is new and holds this group's tests.
