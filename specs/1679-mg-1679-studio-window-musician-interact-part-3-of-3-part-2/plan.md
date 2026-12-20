# Implementation Plan: Energy target candidate

**Branch**: `feat/g-studio-window` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free core function `arrange::makeEnergyCandidate(song, section, target)` (new files
include/midigenesis/arrange/energy_candidate.h, src/arrange/energy_candidate.cpp) builds the candidate: velocity scale
first (binary search on one common factor), then note splits, longest first, each step refused when any section bar
would pass the busiest bar's raw value; checks the result with `orch::lockViolations` (empty) and refuses when the
section's measured value did not rise. A new GUI box `EnergyCandidateBox` (src/gui/energy_candidate_box.*) shows before,
after and target with Accept and Discard; `StudioShell` connects `EnergyCurvePanel::generationRequested` to it in its
own MG-1679 block. The Energy curve panel files are not edited (feat/g-brief-critique edits them).

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the box only
**Primary Dependencies**: arrange (requestEnergyGeneration), orchestration (lockViolations), timeline
(songFingerprint), core (TimeMap, region locks)
**Testing**: new tests/gui/test_energy_candidate.cpp, registered as `backlog.cap_0242.ac02_energy_target_candidate` =
`mg_studio_tests test_energy_candidate candidateRaisesSection acceptDiscardStale refusals` (offscreen, timeout 300)
**Constraints**: mg_core stays Qt-free; no provider, no network; deterministic.

## Constitution Check

- Qt-free core: the transformation lives in mg_core (arrange); the box is GUI only. Pass.
- Locks honoured (track, note, section, region) and checked with the shared lock rule. Pass.
- Offline default, no provider: the candidate is deterministic. Pass.
- User approval: the song changes only on Accept, as one undo step; stale refusal. Pass.
- Proportionate verification: one test file, three slots. Pass.

## Project Structure

```text
include/midigenesis/arrange/energy_candidate.h   # EnergyCandidate, makeEnergyCandidate, sectionMeasuredEnergy
src/arrange/energy_candidate.cpp
src/gui/energy_candidate_box.h/.cpp              # the non-modal box
src/gui/studio_shell.cpp                         # MG-1679 block: connect the panel's request to the box
tests/gui/test_energy_candidate.cpp
tests/qt/CMakeLists.txt                          # registration
```

## Complexity Tracking

None. Post-design re-check: unchanged, all pass.
