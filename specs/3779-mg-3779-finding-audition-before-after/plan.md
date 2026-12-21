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

## Amendment 2026-12-21: the place in the studio

- **Where**: a tab of its own in the Roles dock, beside the agent findings tab in the page Review > AI findings, and View > Roles >
  Finding audition. Not inside the agent findings tab: `RoleViewsHost` builds that tab only for a session on a workspace, and
  the only findings with a repair preview today come from the SMF import report, which exists without either.
- **Findings**: `shell::inspectorFindings(song, importReport)`, the list the context inspector shows. `StudioDocument`
  keeps the import report with the song object it was read with; it is not stored in a project.
- **Audition**: the panel's own `AbAuditionController` on the studio's transport and MIDI output, so a loaded comparison
  stays. Its keys are `finding.ab*` in the scope `panel:dockRoles`.
- **Files**: src/gui/{role_views_host,finding_audition_panel,document,mainwindow,studio_shell,panel_help}, src/shell/levels.cpp,
  resources/ux/ia-catalogue.json, tools/repo_check/data/ux/{keyboard,capability-map}.md, tests/gui/test_finding_audition.cpp,
  tests/gui/test_role_views_dock.cpp, tests/qt/CMakeLists.txt.
- **Test**: `gui.critique.finding_audition_in_the_studio`.
