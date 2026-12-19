# Implementation Plan: An expectation explanation that names only what the model reads

**Branch**: `feat/w1-g023-studio-song-cli` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

The MG-225 expectancy model gets one named definition of its inputs (`ExpectancyInputs` and the name list beside it) and
an overload that scores from that structure, so the explanation's input list is the model's own. A Qt-free analysis
function picks the melody line, scores every note through that overload and builds the explanation; the studio command
`melody expectancy` prints it.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new (mg_core, the studio command table)

**Storage**: none (read-only)

**Testing**: `backlog.cap_0233.ac01_expectation_explanation_only_model_inputs` (an mg_core_tests check with planted
changes) and the studio catalogue examples (the command's own examples run in the catalogue tests)

**Target Platform**: Windows x64 (record), Linux, macOS

**Project Type**: desktop application with command lines

**Performance Goals**: linear in the melody's notes

**Constraints**: Qt-free core; offline; the model's weights and scores unchanged (MG-225 tests stay green)

**Scale/Scope**: `include/midigenesis/generators/melodic_expectation.h`, `src/generators/melodic_expectation.cpp`,
`include/midigenesis/analysis/expectancy_explain.h`, `src/analysis/expectancy_explain.cpp`,
`src/cli/studio/studio_song_measure.cpp`, `src/cli/studio/studio_core.h`, `src/cli/studio/studio_commands.cpp`, tests

## Constitution Check

- I (native toolchains, Qt-free core): new core code is standard C++ in mg_core. Pass.
- II (offline, deterministic): no network; same song, same bytes. Pass.
- III, IV (modules, MIDI correctness): an added read-only module; no MIDI writing. Pass.
- V (proportionate verification): one acceptance check with five planted changes and one real change. Pass.
- VI (honest results): the output says it is a model estimate, not a perceptual measurement. Pass.
- VII (privacy, provenance): nothing sent; the MG-225 provenance is unchanged. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/generators/melodic_expectation.h   # ExpectancyInputs, kExpectancyInputNames, breakdown(const ExpectancyInputs&)
src/generators/melodic_expectation.cpp
include/midigenesis/analysis/expectancy_explain.h       # melodyLine(), explainExpectancy(), expectancyExplanationJson()
src/analysis/expectancy_explain.cpp
src/cli/studio/studio_song_measure.cpp                  # studio melody expectancy (and the MG-1648/1649 commands)
src/cli/studio/studio_core.h, studio_commands.cpp       # addSongMeasureCommands(r)
tests/core_standalone/expectancy_explain_check.cpp, tests/analysis/CMakeLists.txt
```

## Complexity Tracking

No violation.
