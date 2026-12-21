# Implementation Plan: Audition a finding before and after its repair (MG-3779)

**Branch**: `feat/g-critique-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free planning step `shell::planFindingAudition(song, finding)` (beside `requestRepair`, MG-1057) builds the repaired
copy with the existing lock and scope rule and returns the pair, the finding's start bar and last bar (end tick minus
one, 1-based), the loop bars and one sentence; a refusal carries the repair's code and reason and no copy. A new studio
panel `FindingAuditionPanel` (src/gui) lists the findings the host gives it (code, location text, message), has
"&Audition before and after repair", and on a plan loads the existing `AbAuditionController` with A = the song and B =
the repaired copy, labels "before repair"/"after repair", sets the start bar and the loop region (lead-in and lead-out one
bar). It embeds the existing `AbAuditionPanel` for play, switch and stop. A refusal is stated and the controller is not
touched. Nothing is committed or sent.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (gui only) | **Primary Dependencies**: mg_core shell findings_repair (new
function), analysis findings, export ab_audition; gui AbAuditionController/AbAuditionPanel, qt TransportService |
**Testing**: new `gui.critique.finding_audition_before_after` (tests/gui/test_finding_audition.cpp, slot
beforeAfterAtLocation, offscreen, TransportService without a device); new Qt-free `core.finding_audition_plan` cases in
tests/core_standalone/findings_repair_check.cpp (existing driver, new mode) | **Constraints**: mg_core stays Qt-free; no
listening claimed; the song is never modified.

## Constitution Check

- II Qt-free core: the plan function is in mg_core shell, no Qt. PASS.
- IV/V Honest verification: tests check loaded material, positions, loop bars and switches ([LOGICAL]); no listening claim. PASS.
- Studio 2.0 human control: nothing is committed; the repaired copy is only auditioned. PASS.

## Project Structure

```text
include/midigenesis/shell/findings_repair.h   # FindingAudition, planFindingAudition
src/shell/findings_repair.cpp                  # planFindingAudition
src/gui/finding_audition_panel.h/.cpp          # the panel (glob-added)
tests/core_standalone/findings_repair_check.cpp + tests/findings_repair.cmake   # core.finding_audition_plan
tests/gui/test_finding_audition.cpp (glob-added) + tests/qt/CMakeLists.txt     # gui.critique.finding_audition_before_after
```
