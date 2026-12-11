# Implementation Plan: First-song task path audit

**Branch**: `round8/mg-1074-1077-taskpaths` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1074-mg-1074-first-song-task-path-audit/spec.md`

## Summary

Add an Export MIDI way forward to the Simple Compose page so a first song goes describe -> create -> (listen) ->
export without leaving Compose, write the task-path inventory of the four first-song paths, and prove with one
offscreen key-only test that the page path needs fewer interactions than the menu path it replaces, that every
Professional action/dock/shortcut recorded before the change still exists, and that the run writes an honest task log.
The Qt-free flow (`mg::shell::FirstSongFlow`) gains an "export available" fact and an export guide step; the page
gains an Export MIDI button (Tab order after the primary action) that calls the existing
`MainWindow::exportProductionMidiTo` through an injectable folder provider. Existing next-action and status strings
stay byte-identical so the MG-394/MG-539/MG-553/MG-568 tests keep their results.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang on Linux/macOS dev platforms)

**Primary Dependencies**: mg_core (Qt-free flow), Qt 6 Widgets (mg_gui page), existing exporter
(`exporter::exportProductionMidi`), existing SMF reader for the test oracle

**Storage**: files written only by the existing production export into the chosen folder; task log JSON at
`MG_FIRST_SONG_REPORT` when set

**Testing**: CTest: `core.shell_simple` (extended, Qt-free) and new `test_first_song_task_path` (tests/gui glob,
offscreen, RUN_SERIAL, TIMEOUT 300)

**Target Platform**: Windows x64 of record; Linux/macOS dev builds compile the same code

**Project Type**: desktop application (studio) plus Qt-free core library

**Performance Goals**: none new; the compose job is the existing offline engine (the test waits up to 120 s)

**Constraints**: zero outbound connections (test counts QNetworkAccessManager requests = 0 via the existing
application-wide guard used by MG-568); key events only (pointer count 0); no change to the song, revision or locks by
export; no new global shortcut (page-scoped Alt+X only, see spec Clarifications note); Qt-free core

**Scale/Scope**: 4 audited paths; one new page control; one new test; ~6 files touched

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Result |
|-----------|-------|--------|
| I Native toolchains | C++/CMake only; test via the tests/gui glob and shell.cmake; no Python | PASS |
| II Local-first, offline, deterministic core | Compose and export are offline; flow logic stays in mg_core (no Qt); zero outbound connections asserted | PASS |
| III Modular engines, safe integrations | Uses the existing production exporter unchanged; no provider path touched | PASS |
| IV Verified MIDI correctness | Exported song file is parsed back and its notes compared with the document's song | PASS |
| V Test-first, evidence-backed | Tests written before the page change; logs named in quickstart | PASS |
| VI Honest quality, no unsupported claims | Task log records software timings only; human time/friction "not evaluated"; no participant | PASS |
| VII Provenance, privacy, licence | No paths beyond the file name in the status text; no user data in the log beyond the run's temp folder names | PASS |
| Studio 2.0 control | Export never changes song, revision, selection or locks; existing destination refused, never overwritten | PASS |

No violations; Complexity Tracking not needed.

## Project Structure

### Documentation (this feature)

```text
specs/1074-mg-1074-first-song-task-path-audit/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── task-path-inventory.md      # FR-005 inventory (written in implement)
├── contracts/
│   ├── first-song-flow.md      # Qt-free flow additions
│   └── task-log.md             # MG_FIRST_SONG_REPORT JSON
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/shell/simple.h      # FirstSongFlow::exportAvailable(), exportGuideStep()
src/shell/simple.cpp
src/gui/simple_compose_page.h/.cpp      # Export MIDI button, folder provider, export status line
src/gui/studio_shell.cpp                # only if the audit marks a shell step removed (else untouched)
src/gui/quick_start_wizard.cpp          # only if the audit marks a wizard step removed (else untouched)
src/gui/level_presenter.cpp             # only if the audit marks a level step removed (else untouched)
tests/core_standalone/shell_simple_check.cpp   # flow export cases
tests/gui/test_first_song_task_path.cpp        # key-only offscreen run, task log, superset check
tests/fixtures/r8/mg1074/professional_surface_before.txt  # recorded Professional actions/docks/shortcuts
tests/fixtures/r8/mg1074/task_paths.json                  # inventory step counts (before/after per path)
tests/qt/CMakeLists.txt                                   # RUN_SERIAL TIMEOUT 300 for the new test
```

**Structure Decision**: keep the established split: state and wording rules in the Qt-free `mg::shell` flow, widgets
in `mg_gui`, Qt-free checks in `core.shell_simple`, the window test in tests/gui. Files owned by the other G-slot
(ab_audition*, variant_generation_panel, compare_dock, candidate_decisions_panel) are not touched.

## Complexity Tracking

Not applicable.
