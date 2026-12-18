# Implementation Plan: Song factory panel in the studio (MG-3661)

**Branch**: `feat/mg-3661-factory-panel` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

A Qt Widgets panel, `FactoryPanel`, in src/gui with four pages (Briefs, Sheets, Run, Songs) that calls the same
Qt-free functions the `midigenesis factory` commands call: MG-3653 pools, MG-3654/3667 sheets and prompts, MG-3659
records, MG-3663 notes, MG-3672 decisions and rebuild, and MG-3656's batch runner (`mg::ai::factory`). One small
Qt-free helper lists a run's song records and reads `picks.json`. The run page runs `runFactory` on a worker thread
with a route resolver the studio injects (the same resolver signature `midigenesis_ws` uses); Pause, Resume and Stop
write the runner's flag files; the cell table is re-read from the run folder. The panel is a tab of the AI composer
dock. The run page is built last, after MG-3656 is on the integration branch.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (src/gui only)
**Primary Dependencies**: mg_core (`mg::factory` brief/prompt/record/notes; `mg::ai::factory` runner from MG-3656);
mg_qt (the host route resolver, moved from src/cli_ws when MG-3656 lands, see research R3)
**Storage**: files only: the run folder of MG-3656, song folders of MG-3659; the person's author name in QSettings
**Testing**: `tests/core/test_factory_songs.cpp` (`core.factory_songs`, Qt-free) and
`tests/gui/test_factory_panel.cpp` (`test_factory_panel`, offscreen, mock route only, RESOURCE_LOCK qt-offscreen)
**Target Platform**: Windows x64 primary; Linux and macOS through CI
**Project Type**: desktop app panel + small library helper
**Performance Goals**: cell state shown within 2 s of its record (FR-016); listing 500 song folders well under 1 s
**Constraints**: Qt-free core; no QProcess or network in src/gui (threat register); zero outbound connections in tests;
no own send loop, retry or resend (FR-006, FR-009); no route switch (FR-010)
**Scale/Scope**: about 1,100 lines of panel code, 120 lines of helper, 2 test files

## Constitution Check

- I Native toolchains: MSVC/CMake presets; no new tools. PASS
- II Local-first, offline, deterministic core: the helper is Qt-free in mg_core; tests use the mock route; nothing
  connects unless the person approves a plan for a real route (consent before the first call, decision 201). PASS
- III Modular engines, safe optional integrations: the panel drives the existing runner through an injected resolver;
  a missing route is refused as `factory.route_unavailable`, never replaced. No new process start (threat register
  unchanged). PASS
- IV Verified MIDI correctness: rebuild goes through MG-3672 `rebuildMidi`, unchanged. PASS
- V Proportionate verification: one core test and one offscreen panel test; targeted runs only. PASS
- VI No unsupported claims: notes say "not listened to yet" until a person's listen event (MG-3663); mock results are
  labelled mock. PASS
- VII Provenance, privacy: person-authored events name the person; findSecret refuses secrets; no credentials written. PASS

## Project Structure

### Documentation (this feature)

```text
specs/3661-mg-3661-factory-panel/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/panel.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/factory_songs.h   NEW  listSongs(runDir), readPicks(runDir)
src/orchestration/factory_songs.cpp                 NEW  Qt-free (mg_core glob)
src/gui/factory_panel.h / .cpp                      NEW  FactoryPanel: Briefs, Sheets, Songs pages
src/gui/factory_run_page.h / .cpp                   NEW  Run page (MG-3656 runner on a worker thread); built last
src/gui/studio_shell.cpp                            EDIT add the "Song factory" tab to the AI composer
include/midigenesis/qt/factory_routes.h, src/qt/factory_routes.cpp
                                                    MOVED the host resolver from src/cli_ws/factory_host.cpp
                                                         (mg::qt::resolveFactoryRoute); factory_host wraps it
include/midigenesis/ai/factory.h, src/ai/factory/*  EDIT attemptFolder(run, cell, attempt)
include/midigenesis/orchestration/factory_cells.h, src/orchestration/factory_cells.cpp
                                                     NEW  readCellsOrBriefPool moved here from the CLI (one pool reader;
                                                          orchestration, as orchestration -> ai is the recorded edge)
tests/core/test_factory_songs.cpp                   NEW  core.factory_songs
tests/core/CMakeLists.txt (or factory .cmake)       EDIT register core.factory_songs
tests/gui/test_factory_panel.cpp                 NEW  globbed; TIMEOUT 300, RESOURCE_LOCK qt-offscreen
tests/qt/CMakeLists.txt                             EDIT test properties for test_factory_panel
```

**Structure Decision**: the panel is two classes so the run page (which needs MG-3656) can land last without touching
the other pages.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|------|------------|--------------------------------------|
| Moving the host resolver into mg_qt | AC-2: the studio and `midigenesis_ws` must use the same routes | A copy in src/gui would be a second path; starting `midigenesis_ws` from the studio adds a QProcess surface |
