# Implementation Plan: Export assistant audio previews record their SoundFont and licence

**Branch**: `feat/mg-3701-preview-soundfont-record` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3701-mg-3701-export-assistant-soundfont-record/spec.md`

## Summary

The export assistant (MG-524, Qt-free core in src/export/export_assistant.cpp) learns which instrument source will play
the previews already when it plans. `planAssistantExport` gets an optional instrument-source argument (default none, so
every existing caller and test is unchanged); when audio previews are selected and that source plays a SoundFont
(`SynthBackend::soundFont()`, MG-3522), each planned preview is followed by its record entry of a new kind
`AssistantKind::SoundFontRecord`. `runAssistantExport` plans with the backend it was given, places each preview and then
its record (MG-3522 `soundFontRecordText`, renderer name from `nameFor` for that preview's song). The studio dialog
passes the same backend to the plan it shows, so the changed-target check (MG-1529) compares like with like.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets)
**Primary Dependencies**: mg_core export library (MG-3522 soundfont_record), Qt Widgets only in the dialog
**Storage**: files in the export destination folder
**Testing**: CTest standalone checks (`core.soundfont_record`, `core.export_assistant_standalone`, `core.audio_integration`,
export guard round-trip tests), Qt dialog tests touched only if they exist for the assistant dialog
**Target Platform**: Windows x64 (record), Linux and macOS dev
**Project Type**: desktop application with a Qt-free core
**Performance Goals**: none new (one small JSON per preview)
**Constraints**: core Qt-free; oscillator plans and files byte-identical; no time stamp or path in records
**Scale/Scope**: about 40 lines in the assistant, 2 in the dialog, 1 enum value, tests

## Constitution Check

- Qt-free core (Principle I/II): the change in src/export stays Qt-free; the dialog is GUI code. PASS.
- Offline default, no network: no network. PASS.
- Preserve historical fixtures: oscillator paths unchanged; no fixture hash changes. PASS.
- Locks/transactions: the assistant never changes the song. PASS.
- No Music-lane numbers touched. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3701-mg-3701-export-assistant-soundfont-record/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/assistant-plan.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/export/export_assistant.h   # AssistantKind::SoundFontRecord; planAssistantExport(..., const SynthBackend* = nullptr)
src/export/export_assistant.cpp                 # plan entries; record after each placed preview
src/gui/export_assistant_dialog.cpp             # plan built with backend_()
tests/core_standalone/soundfont_record_check.cpp  # assistant cases (SoundFont, planted wrong pair)
tests/core_standalone/export_assistant_check.cpp  # oscillator plan unchanged with a non-SoundFont backend argument
```

**Structure Decision**: extend the existing export assistant and MG-3522 test; no new target or test registration.

## Complexity Tracking

None.
