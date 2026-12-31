# Implementation Plan: Cost per attempted and per accepted song of a factory run, with the time it took (MG-4019)

**Branch**: `feat/mg-1376-4019` | **Date**: 2026-12-31 | **Spec**: [spec.md](spec.md)

## Summary

A second read-only report over one factory run folder. It takes every cost from MG-1376's `acceptedCosts` and adds what that report
leaves out: the cost per attempted song, the times, the figures per route, and MG-2354's outcome tally over the planned songs.
`acceptedCosts` therefore hands out the list of attempts that it priced. Nothing is sent, written or retried.

## Technical Context

**Language/Version**: C++20 (MSVC primary, GCC/Clang)
**Primary Dependencies**: `acceptedCosts` (MG-1376), `cellStates` (ai/factory.h), `tallyOutcomes` (MG-2354)
**Storage**: none new; reads run.json, picks.json, the attempt records and their recovery files
**Testing**: Qt-free program `factory_song_cost_check` as `backlog.cap_0052.ac02_show_cost_valid_output`; command test
`cli.cap_0052_factory_song_cost`; the tally's own rules in `backlog.r8_081.ac01`
**Target Platform**: Windows x64 (record), Linux and macOS (development)
**Project Type**: desktop app with a Qt-free core and a command line
**Performance Goals**: one more pass over the records (a few hundred)
**Constraints**: read only; no connection; no credential; Qt-free
**Scale/Scope**: one header, one source file, one command row, two tests

## Constitution Check

- Qt-free, offline core: the report lies in mg_core and opens files only. Pass.
- Spend safety: no request is sent or repeated, and no booking is changed. An attempt with a doubtful end is listed as possibly
  charged, the careful side. Pass.
- Honest evidence: an unknown cost or time is never 0; mock runs are named; the share stands with the number of mock songs. Pass.
- Tests: planted folders only, and test-first. Pass.
- Checked again after the design below: no change.

## Project Structure

### Documentation (this feature)

```text
specs/4019-mg-4019-factory-song-cost/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/song-cost.md
└── checklists/requirements.md, checklists/song-cost.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/factory_accepted_cost.h, src/orchestration/factory_accepted_cost.cpp   # the priced attempts and the cost words are shared
include/midigenesis/orchestration/factory_song_cost.h, src/orchestration/factory_song_cost.cpp           # new
include/midigenesis/ai/provider.h, src/ai/provider/provider.cpp        # failureKindFromName, the way back from failureKindName
src/workspace/durable_tool_loop.cpp                                    # uses it instead of its own list
include/midigenesis/ai/outcome_tally.h, src/ai/provider/outcome_tally.cpp, src/ai/provider/resilience.cpp   # MG-2354's additions, own commits
src/cli/factory_batch_cli.cpp                                          # row `song-cost`
tests/core_standalone/factory_song_cost_check.cpp, tests/privacy_provider.cmake
tests/cli/factory_song_cost.cmake, tests/cli/CMakeLists.txt
tests/core_standalone/outcome_denominator_check.cpp                    # MG-2354's additions
```

**Structure Decision**: beside MG-1376's report in `orchestration`, since it needs that report and `readPicks`. Sources are globbed.
The generated lists (command reference, interface index) need a build and are renewed with the first one.
