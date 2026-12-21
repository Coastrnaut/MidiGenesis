# Implementation Plan: Finding audition panel docked in the studio (MG-3794)

**Branch**: `feat/g-critique-3` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

The MG-3779 `FindingAuditionPanel` gets a studio host mode: `followDocument(StudioDocument*)`. It observes
`StudioDocument::changed` and `songLoaded`, compares the shown song with the song the panel holds, invalidates its loaded
pair at once when they differ, and refreshes song and findings (`shell::inspectorFindings` with the document's import
report) from a short coalescing timer while visible, on show, and always before an audition. `StudioDocument` keeps the
import report of each song of the session (by the MG-1562 song number), given with `loadSong`. `StudioShell` docks the
panel as `dockFindingAudition` (Edit page, professional level, right area) with View > Panels > Finding audition
(Ctrl+Alt+F). The panel has its own `AbAuditionController`; a before-load hook on both controllers cancels the other one,
so only one pair exists on the single transport.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets | **Primary Dependencies**: gui FindingAuditionPanel, AbAuditionController,
AbAuditionPanel, StudioDocument, StudioShell; mg_core shell inspector and layout tables | **Storage**: none |
**Testing**: `gui.critique.finding_audition_docked`, `gui.critique.finding_audition_refreshes_on_revision` (offscreen
MainWindow, studio2 shell, no audio device), plus the existing dock, keyboard, palette and catalogue checks |
**Constraints**: mg_core stays Qt-free; the song is never written; nothing is sent; no `mainwindow.cpp` change beyond
passing the import report to `loadSong` | **Performance**: findings are worked out at most once per 150 ms pause of edits and
never while the panel is hidden

## Constitution Check

- II Qt-free core: only the panel tables in mg_core shell change. PASS.
- V Honest verification: [LOGICAL] tests of loaded material, refusals and focus; no listening claim. PASS.
- VI No unsupported claims: a song without import details is shown as not estimable. PASS.
- Studio 2.0 human control: no accept command on a repair; nothing is committed. PASS.

## Project Structure

```text
src/gui/finding_audition_panel.h/.cpp      # followDocument, refreshNow, stale handling, side wording
src/gui/ab_audition_controller.h/.cpp      # setBeforeLoad hook
src/gui/ab_audition_panel.h/.cpp           # listenOnly(): own key ids, no accept, side names
src/gui/document.h/.cpp                    # import report per song of the session
src/gui/mainwindow.cpp                     # importMidiFile passes the report (one line)
src/gui/studio_shell.h/.cpp                # dock, menu command, key, hooks
src/gui/panel_help.cpp, src/shell/layout.cpp, src/shell/levels.cpp, src/shell/palette.cpp
resources/ux/ia-catalogue.json + MANIFEST.json + tests/governance/r8/resources_digests.cmake
tools/repo_check/data/ux/keyboard.md, capability-map.md; generated panel reference and IA view
tests/gui/test_finding_audition.cpp, tests/qt/CMakeLists.txt
```
