# Implementation Plan: Import, Open, Compose and New say so when the song was not replaced

**Branch**: `feat/locks-central` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3935-mg-3935-load-song-reports-refusal/spec.md`

## Summary

`StudioDocument::loadSong` returns a `Status`. In a song folder it stores the waiting edits, then stores the new song and waits
for the answer, as an approval does; only then the song on screen changes. The five commands of the main window use one helper
that turns a refusal into one text. A composed song that is refused is kept by the main window; its notice and the Compose page
offer to use it.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake presets

**Primary Dependencies**: mg_core (`orchestration/lock_check`, `workspace/document_bridge`, `shell/simple`,
`shell/notifications`), Qt 6 Widgets

**Storage**: no format changes

**Testing**: CTest `core.shell_simple`, `core.shell_notifications` (state and notice), new `test_song_not_replaced` (offscreen main
window, real 500 ms, song folder and classic song), changed `test_document_workspace`

**Target Platform**: Windows x64 (of record), Linux, macOS

**Project Type**: desktop app over one Qt-free core

**Performance Goals**: one synchronous store per command, as an approval has today; no store on the way of a drag

**Constraints**: texts of success, versions and undo steps of the five commands unchanged when nothing refuses (FR-009)

**Scale/Scope**: six source files, about 180 lines besides tests

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: nothing new. PASS
- II. Offline, deterministic core: no network; using a kept song sends nothing. PASS
- III. Modular engines: state and notice are Qt-free; the window only shows them. PASS
- IV. MIDI correctness: the kept song is stored as it was composed. PASS
- V. Proportionate verification: core checks, window test, planted fault (SC-005). PASS
- VI. No unsupported claims: a success text appears only after the store has answered. PASS
- VII. Provenance, privacy: the kept song stays in memory; its provenance is part of the song. PASS
- Studio 2.0: locks enforced, paid results not thrown away. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3935-mg-3935-load-song-reports-refusal/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/song-not-replaced.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
src/gui/document.h, src/gui/document.cpp                 loadSong returns a Status after the store has answered
src/gui/mainwindow.h, src/gui/mainwindow.cpp             one helper for five commands, the kept song
src/gui/simple_compose_page.h, src/gui/simple_compose_page.cpp   state "kept", button "Use the composed song"
src/gui/notification_area.cpp                            action of the notice
include/midigenesis/shell/simple.h, src/shell/simple.cpp
include/midigenesis/shell/notifications.h, src/shell/notifications.cpp
tests/core_standalone/shell_simple_check.cpp, shell_notifications_check.cpp
tests/gui/test_song_not_replaced.cpp                     new
tests/gui/test_document_workspace.cpp                    MG-1562 case: refused at once also with a delay
```

**Structure Decision**: no new library file; the state belongs to the flow of the Compose page, the song to the window.

## Complexity Tracking

No violations.
