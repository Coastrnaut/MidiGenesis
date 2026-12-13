# Implementation Plan: Section clips by command and in the window

**Branch**: `feat/b1000-export-2-next` | **Date**: 2026-12-13 | **Spec**: [spec.md](spec.md)

## Summary

The production export can already write clips. This feature adds three small functions beside it: one names a clip for every section, one reads the text of `--clips`,
and one says which files the clips will have without writing them. `midi-export`, `studio export` and the guided export use these three and leave the writing to the
existing code.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new (Qt 6 Widgets in the window only)

**Storage**: the files named in the contract; one new entry in the window's settings

**Testing**: CTest: `cli.midi_export.clips` (new), `cli.studio_export_production`, `test_production_midi` and `test_export_assistant` (extended); written and compiled,
not run in this build phase

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with command lines

**Performance Goals**: the list in the window is made again at every key press in the name field, so finding the clip files only looks at the events and copies none

**Constraints**: exports without clips byte-identical; Qt-free core; no network

**Scale/Scope**: existing exporter, commands and dialog; no new module

## Constitution Check

- I (native toolchains, Qt-free core): the new functions are core code without Qt; only the dialog uses Qt. Pass.
- II (offline, deterministic): no network, no clock in any output. Pass.
- III, IV (modules, MIDI correctness): the clip files are read back by the independent reader. Pass.
- V (test first): each test has a refused case; running them is left to the final test run. Pass.
- VI (honest results): nothing is claimed about a DAW. Pass.
- VII (privacy, provenance): the settings keep one yes or no. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/export/production_midi.h     # sectionClips, parseClips, productionClips, clipListText
src/export/production_midi.cpp
include/midigenesis/export/export_assistant.h    # AssistantChoice::sectionClips, AssistantKind::SectionClip
src/export/export_assistant.cpp
src/cli/main.cpp                                 # midi-export --clips
src/cli/studio/studio_core.cpp                   # the option
src/cli/studio/studio_album_export.cpp           # studio export --clips, its published description
src/gui/export_assistant_dialog.h, .cpp          # the box
tests/cmake/midi_export_clips.cmake              # new
tests/cli/studio/export/studio_export_production.cmake
tests/unit/test_production_midi.cpp
tests/core_standalone/export_assistant_check.cpp
tests/gui/test_export_assistant.cpp
docs/cli/README.md, docs/lab/reference/guides/daw-compatibility.md, docs/guides/professional.md
```

**Structure Decision**: extend the existing exporter, commands and dialog.

## Complexity Tracking

No violation.
