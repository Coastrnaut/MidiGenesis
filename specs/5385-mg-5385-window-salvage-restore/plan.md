# Implementation Plan: Salvage restore in the window (MG-5385)

**Branch**: `feat/night-group-2-ways` | **Date**: 2026-12-31 | **Spec**: [spec.md](spec.md)

## Summary

The window calls `salvageAsNewWorkspace` after a question and puts its report into words; the same words are made from the stored report.

## Technical Context

C++20, Qt Widgets, no new dependency. Tests in the real window, offscreen, with real song files.

## Constitution Check

- Qt-free core: nothing in the core changes. Pass.
- Offline: nothing is sent. Pass.
- The person's song: the damaged file is only read; the yes is explicit. Pass.

Checked again after the design (research.md, data-model.md, contracts): Pass, no violation.

## Decisions

- One question for both ways in, so that the promise about the damaged song is written once.
- One text for the report after the salvage and later, so that AC-3 can compare them.
- The words are in src/gui, because times and lists follow the computer's language settings.

## Project Structure

- src/gui/salvage_dialog.h, src/gui/salvage_dialog.cpp; src/gui/mainwindow.cpp (two File actions, `restoreInteractive`, `salvageInteractive`,
  `showSalvageReport`, the notice of a damaged song); `StudioDocument::salvageReport` in src/gui/document.cpp
- tests/gui/test_mg5385_salvage_window.cpp; the two new actions in tests/cli/studio/audit/coverage-map.json and tests/cli/studio/parity/parity-map.json
- docs/guides/professional.md
