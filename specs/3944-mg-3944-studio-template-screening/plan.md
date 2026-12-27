# Implementation Plan: The template panel shows the screening result and its explanation

**Branch**: `feat/mg-3940-3946-studio-parts` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3944-mg-3944-studio-template-screening/spec.md`

## Summary

The prompt template panel (MG-449) asks the core for each template's screening explanations (MG-2511
`explainTemplateScreening`, `screeningNoticeText`) and shows a count on every row, the full notice of the selected
template in a new area under the description, and, when a typed value is refused for screening, the core notice of each
such value (`explainScreening(value, parameterId)`). No core change; nothing is sent.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: Qt 6 Widgets; mg_core `mg::composer` templates API used as it is
**Storage**: none
**Testing**: QtTest offscreen `tests/gui/test_template_screening.cpp` (tests/gui glob, mg_studio_tests); planted templates
through the test seam; built-ins through the normal list
**Target Platform**: Windows x64 of record; Linux and macOS builds unchanged
**Project Type**: desktop application (studio)
**Performance Goals**: the built-in catalogue is small; screening each row on refill is text only
**Constraints**: mg_core unchanged; the hidden character itself is never shown (the core names it by code point)
**Scale/Scope**: src/gui/template_panel.h/.cpp, one new test file

## Constitution Check

- I Native toolchains: no new tool. PASS
- II Local-first, offline core: no core change, nothing sent. PASS
- III Modular, safe integrations: the panel only shows core results; the seam replaces the list source in tests only. PASS
- IV MIDI correctness: not touched. PASS
- V Proportionate verification: one offscreen test; the existing template panel tests stay. PASS
- VI Honest quality: no explanation of its own; "nothing found" only when the core list is empty. PASS
- VII Privacy: no change to what is stored or sent. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
specs/3944-mg-3944-studio-template-screening/  spec, plan, research, data-model, quickstart, tasks, contracts/, checklists/
src/gui/template_panel.h, .cpp                 # row suffix, tooltip, area label, typed-value explanation, test seam
tests/gui/test_template_screening.cpp          # new offscreen test
```

**Structure Decision**: two static text functions on the panel keep the wording testable; the panel calls them.

## Complexity Tracking

None.
