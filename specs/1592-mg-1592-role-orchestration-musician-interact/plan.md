# Implementation Plan: Paused work shown apart from failed composition (MG-1592)

**Branch**: `feat/b1000-roles-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The outcome of MG-4432 gets a third value, paused: every missing part was stopped by a limit or by the person. The report
lists paused and failed parts separately and one state per song section with its stored draft. The song flow's last step
says paused or failed and names the sections that have changes waiting, computed from the bars each change touches.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_orchestration (song_outcome, coordinator proposals), mg_gui (song flow)
**Storage**: none added; report fields only
**Testing**: CTest `backlog.cap_0216.ac01_separate_paused_work_failed_composit` (Qt-free, scripted mocks)
**Target Platform**: Windows x64 of record; Linux, macOS development
**Project Type**: desktop app with Qt-free core
**Performance Goals**: one pass over windows and proposals
**Constraints**: additive JSON; showing a status sends and resumes nothing
**Scale/Scope**: up to 64 sections, 32 proposals

## Constitution Check

- I PASS (Windows of record; nothing platform specific). II PASS (offline, deterministic, Qt-free core). III PASS (no
  provider call is added; mock providers only in tests). IV PASS.
- V PASS (tests and planted failures written with the code; run deferred to the final test run by the owner's
  build-1000 rule). VI PASS (paused and failed are never mixed). VII PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/full_song_workflow.h   # SectionState, outcome paused
src/orchestration/song_outcome.cpp                       # split lists, section states, section change counts
src/gui/ai_song_flow.cpp                                 # last step text
tests/orchestration/song_outcome/paused_or_failed_check.cpp
```

**Structure Decision**: same file as the MG-4432 outcome, because it is the same decision.

## Complexity Tracking

None.
