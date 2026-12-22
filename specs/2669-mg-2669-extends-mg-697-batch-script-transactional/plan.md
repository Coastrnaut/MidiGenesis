# Implementation Plan: MG-2669 Replay on the pinned build

**Branch**: `feat/r7-g095-studio-cli` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`studio replay` gains the boolean `require_build` (`--require-build`). Right after the transcript is parsed, when the flag
is set and the header `build` differs from `thisBuild().toJson()`, replay fails with `studio.replay.build` (exit 7) before
the pin checks, the start-content check or any line. The code joins `studio.replay.start` in the refused exit class.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_studio_cli (studio_script.cpp, studio_core.cpp) ·
**Storage**: transcript JSON lines (unchanged) · **Testing**: new mode `pinned` of r6_studio_script_check
(mg_core_tests), test `backlog.mg2669.ac01_pinned_build_replay`; existing `core.r6_studio_script_atomic`,
`core.r6_studio_script_refs`, `cli.r6_studio_script`, `cli.r6_studio_replay` unchanged ·
**Target Platform**: Windows x64 (record), Linux, macOS · **Project Type**: CLI ·
**Constraints**: Qt-free; byte identity without the flag · **Scale/Scope**: one parameter, one code, one test mode

## Constitution Check

- Transactional and honest replay (no identity claimed on another build when the person asks for the pin): pass.
- Qt-free core and offline: pass. Exit codes unified (the new code maps to the existing refused class): pass.

## Project Structure

```text
specs/2669-mg-2669-extends-mg-697-batch-script-transactional/ (spec, plan, research, data-model, contracts/replay-pin.md, quickstart, tasks)
src/cli/studio/studio_script.cpp      # require_build param, check, catalog param and example
src/cli/studio/studio_core.cpp        # studio.replay.build -> kExitRefused (both lists beside studio.replay.start)
tests/cli/studio/script/studio_script_core_check.cpp  # mode pinned
tests/core/CMakeLists.txt             # registers backlog.mg2669.ac01_pinned_build_replay
docs/cli/README.md, tests/resources/generated/reference/cli/*.md  # docs and regenerated catalogs
```

## Complexity Tracking

None.
