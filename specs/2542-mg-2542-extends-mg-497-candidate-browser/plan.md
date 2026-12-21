# Implementation Plan: Tag filter of the candidate browser (MG-2542)

**Branch**: `feat/g-studio-window-4` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

The browser's rows carry the tags of the candidate's latest annotation (MG-503). The filter, the offered values and the
panel get one more field.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets | **Storage**: none added
**Testing**: `mg_core_tests candidate_browser_check`; `mg_studio_tests test_candidate_browser_panel filterByTag` ->
`backlog.r8_269.ac01`
**Constraints**: read only; one annotation read per task, not per candidate

## Constitution Check

- Qt-free core: the filter is in the orchestration module. PASS
- Read only: nothing is stored by browsing. PASS
- Annotations never go to a provider: unchanged. PASS

## Project Structure

```text
include/midigenesis/orchestration/candidate_browser.h, src/orchestration/candidates/candidate_browser.cpp
src/gui/candidate_browser_panel.h/.cpp
tests/core_standalone/candidate_browser_check.cpp, tests/gui/test_candidate_browser_panel.cpp, tests/qt/CMakeLists.txt
```

See [research.md](research.md), [data-model.md](data-model.md), [contracts/](contracts/), [quickstart.md](quickstart.md).
Post-design constitution check: PASS.
