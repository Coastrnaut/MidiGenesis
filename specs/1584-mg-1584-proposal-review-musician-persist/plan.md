# Implementation Plan: A selected bar range reaches the change request as the same musical range (MG-1584)

**Branch**: `feat/w1-g029-proposal-review` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

The editors' selection-to-context step lives in an anonymous GUI helper (src/gui/context_ai_actions.cpp). It moves into
the Qt-free core as `orch::editorContextFromSelection(selection, surface)`, which also marks a selection that does not
start and end on bar lines (`EditorContext::widened`, not part of the request's canonical JSON or digest).
`orch::contextRangeTicks(song, target)` gives the target's span through the meter-aware time map, and
`orch::contextRangeText(song, target, widened)` the confirmation line (bars, meter of each part, start and end). The
preview stores it (`ContextActionPreview::rangeText`) and prints it as "Range: ..." under the first line.

## Technical Context

**Language/Version**: C++20, Qt-free mg_core (orchestration, timeline); one GUI call site.
**Testing**: new Qt-free check `context_range_check` registered as `backlog.cap_0211.ac01_selected_range_carried_into_request`.

## Constitution Check

- Qt-free core: the new functions are in mg_core; the GUI only calls them. PASS
- Deterministic and offline: pure functions. PASS
- Post-design re-check: FR-004 holds (`widened` stays out of the request's canonical JSON and digest). PASS

No `contracts/` folder: the change is an internal C++ API; the one person-facing format, the range line, is fixed in
the spec's Clarifications.

## Project Structure

```text
include/midigenesis/orchestration/contextual_actions.h  # widened, editorContextFromSelection, contextRangeTicks, contextRangeText, rangeText
src/orchestration/contextual_actions.cpp                # implementations; preview sets rangeText; text() prints it
src/gui/context_ai_actions.cpp                          # uses orch::editorContextFromSelection
tests/core_standalone/context_range_check.cpp           # the ledger test
tests/core/CMakeLists.txt                               # registration
```
