# Implementation Plan: analyze says why there is no chord-tone share

**Branch**: `feat/mg-4739-analyze-chord-reason` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4739-mg-4739-analyze-chord-tone-time-reason/spec.md`

## Summary

Where `analyze` prints the per-track fit, a song without chords gets null for both chord shares and the reason "no chord map".
Nothing changes for a song with chords.

## Technical Context

**Language/Version**: C++20, CMake 3.25 test script

**Primary Dependencies**: none new

**Storage**: none; `analyze` writes nothing

**Testing**: CTest `cli.analyze_no_chords`, through the real program

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: command line program

**Performance Goals**: no measurable change

**Constraints**: byte-identical output for a song with chords

**Scale/Scope**: one place in the program, one test, one paragraph of the reference

## Constitution Check

- Core without Qt: only the command line changes. Pass.
- Offline: no connection. Pass.
- Truthful results: a missing value is null with its reason, never 0. Pass.
- Compatibility: a program that reads the output of a song without chords now meets null instead of 0. This is the purpose; a search
  of src, tests, tools and scripts/experiments found no reader of `melodyChordFit`. Pass.

After the design the answers are the same.

## Project Structure

### Documentation (this feature)

```text
specs/4739-mg-4739-analyze-chord-tone-time-reason/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/melody-chord-fit.md
└── checklists/
```

### Source Code (repository root)

```text
src/cli/main.cpp                              # the per-track lines of analyze
docs/cli/README.md                            # when the shares are null
tests/cli/analyze_no_chords_mg4739.cmake      # the test
tests/cli/fixtures/mg4739-no-chords.mgl       # a plan without chords
tests/cli/CMakeLists.txt                      # its registration
```

**Structure Decision**: the change stays where the output is written. `melodyChordFitByTrack` keeps its result, because the adherence
report, the autonomy loop and the critics read it too.
