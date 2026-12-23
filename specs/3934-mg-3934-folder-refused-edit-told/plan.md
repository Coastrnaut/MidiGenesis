# Implementation Plan: In a song folder a refused edit is told at once, and no waiting edit is lost silently

**Branch**: `feat/locks-central` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3934-mg-3934-folder-refused-edit-told/spec.md`

## Summary

The autosave says in its result which edits a refusal took back. The document turns that into one text and emits it as a
signal, at each of the four places where a refusal can come up. The main window shows the text in its status bar, from where
the notice list takes it as it does today. When a store in progress changes nothing, the autosave keeps the newer edits. The
immediate check of MG-3931 needs no new code, only proof with the real delay.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake presets

**Primary Dependencies**: mg_core (`workspace/autosave`), Qt 6 Widgets (document, main window)

**Storage**: no format changes

**Testing**: CTest `core.workspace_autosave_standalone` (labels, texts, no loss beside a no-change), new
`test_refused_edit_told` (offscreen main window, real 500 ms, song folder and classic song), `test_roll_region_lock` of MG-3928
with the delay

**Target Platform**: Windows x64 (of record), Linux, macOS

**Project Type**: desktop app over one Qt-free core

**Performance Goals**: no work on the UI thread beyond building one text after a refusal

**Constraints**: one notice per refusal; badge states of MG-342 unchanged; no change to what the store decides

**Scale/Scope**: two core files, two studio files, about 80 lines besides tests

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: nothing new. PASS
- II. Offline, deterministic core: no network, text from the labels and the error only. PASS
- III. Modular engines: the words are made in the Qt-free core, the studio shows them. PASS
- IV. MIDI correctness: no song is altered; edits that were lost are now kept. PASS
- V. Proportionate verification: core check, window test, three planted faults (SC-005). PASS
- VI. No unsupported claims: measured in tests with the real delay. PASS
- VII. Provenance, privacy: the notice holds the names of the person's own edits and stays in the window. PASS
- Studio 2.0: accepted work is never lost silently; locks enforced. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3934-mg-3934-folder-refused-edit-told/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/taken-back.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/workspace/autosave.h, src/workspace/autosave.cpp   labels taken back, texts, kept edits
src/gui/document.h, src/gui/document.cpp                               signal at each refusal, undo and redo
src/gui/mainwindow.cpp                                                 shows the text
tests/core_standalone/workspace_autosave_check.cpp
tests/gui/test_refused_edit_told.cpp                                   new
tests/gui/test_roll_region_lock.cpp                                    MG-3928's matrix with the delay
```

**Structure Decision**: no new source file; the change belongs to the autosave and to the document that owns it.

## Complexity Tracking

No violations.
