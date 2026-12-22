# Implementation Plan: A paid AI reply that cannot be used is kept and shown

**Branch**: `feat/locks-central` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3939-mg-3939-verb-panel-reply-kept/spec.md`

## Summary

The Claude API route saves the reply text beside its call records as soon as it arrives, redacted. Both routes report the file with the
reply. The verbs panel holds the last reply. When it is not used, the panel keeps it on show with the reason and the place, and offers Show,
Copy and Delete. If no file holds the full text, the panel asks before the next send, and both windows that hold a panel ask before they close.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), Qt 6 for the studio, CMake presets

**Primary Dependencies**: `ai/api_verb_route` (mg_core), `qt/cli_studio_route`, `AiVerbPanel`, `AiNewSongWindow`, `MainWindow::closeEvent`

**Storage**: one new text file per Claude API reply, `<settings folder>/claude-api/projects/<key>/replies/api-call-<n>.txt`; no change to
existing files

**Testing**: CTest `ai.api_verb_route` check (saving, redaction, folder that cannot be written), GUI test of the panel over both routes with
stand-ins, GUI test of the two windows

**Target Platform**: Windows x64 (of record), Linux, macOS

**Project Type**: desktop program over one Qt-free core

**Performance Goals**: one small file write per reply, off the interface thread for the API route

**Constraints**: no request more than today (FR-005); nothing applied that was refused; no network in tests

**Scale/Scope**: two routes, one panel, two windows

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: PASS
- II. Offline, deterministic core: no connection is added. PASS
- III. Modular engines: saving in the route, showing in the panel, no Qt in the core. PASS
- IV. MIDI correctness: not touched. PASS
- V. Proportionate verification: 3 failures on 2 connections, the unsaved case, two planted faults. PASS
- VI. No unsupported claims: stand-ins are labelled as such. PASS
- VII. Provenance, privacy: redacted on writing, outside the song folder and its archive, deletable. PASS
- No automatic resend: PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3939-mg-3939-verb-panel-reply-kept/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/kept-reply.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/ai/api_verb_route.h, src/ai/api_verb_route.cpp     # saves the reply, reports the file
src/gui/ai_verb_transport.h, api_verb_transport.cpp, cli_verb_transport.cpp  # VerbSendResult names the file
src/gui/ai_verb_panel.h, ai_verb_panel.cpp                             # the kept reply, its controls and its question
src/gui/ai_new_song_window.h, ai_new_song_window.cpp                   # song cannot be stored; question on closing
src/gui/mainwindow.cpp                                                 # question on closing
tests/ai/budget/api_verb_route_check.cpp
tests/gui/test_verb_reply_kept.cpp                                     # new
```

**Structure Decision**: no new product files.

## Complexity Tracking

No violations.
