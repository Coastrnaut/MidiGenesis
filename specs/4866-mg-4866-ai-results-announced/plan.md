# Implementation Plan: Results and limits of the AI windows are announced

**Branch**: `feat/mg-4864-safe-questions` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4866-mg-4866-ai-results-announced/spec.md`

## Summary

The announcement that the alert center makes today becomes a small function that any window can call for its own status line. The four AI
windows call it once per result. The composer session counts its refusals, and the alert center announces when the count grows. The
Claude API's way for the AI panel tells the status bar when its cost limit stopped a request and when a request had room again; the bar
notes it beside the state of the connected AI. Alt+R leaves every button that spends, repeats or removes.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: Qt accessibility events, Qt Test, the fake Claude Code program

**Storage**: none

**Testing**: Qt Test, offscreen, registered by the existing pattern for `tests/gui/test_*.cpp`

**Target Platform**: Windows x64 first; Linux and macOS build the same test

**Project Type**: desktop application

**Performance Goals**: the test ends within its 300 s limit

**Constraints**: no real provider; no focus change; `mg_core` stays free of Qt; consent wording unchanged

**Scale/Scope**: about 21 source files with small changes, 1 new test, 6 changed tests and 2 guides with new keys

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Rule | Result |
|---|---|
| Core stays free of Qt | Pass: only `src/gui` changes |
| Offline by default, no silent fallback, no automatic resend | Pass: nothing is sent; a stop at the limit is said more clearly |
| Minimal content in logs and announcements | Pass: only words that the window shows, nothing is stored |
| Tooling is C++ and CMake | Pass |
| A test and a planted fault for each acceptance point | Pass: see quickstart.md |

Re-check after design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/4866-mg-4866-ai-results-announced/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/announcements.md
├── checklists/requirements.md, checklists/announcements.md
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/     accessible_alerts, ai_verb_panel, brief_editor, factory_ask_view, cli_send_preview, context_action_dialog,
             context_ai_actions, composer_session, mainwindow, api_verb_transport, ai_connection, ai_connection_wiring,
             candidate_decisions_panel, queue_controls_panel, generator_browser, factory_run_page, session_controls_bar,
             energy_curve_panel, connection_status_indicator, export_assistant_dialog, private_marks_panel, storage_dialog
resources/ux/ia-catalogue.json          (keys of the Run page and the batch window)
tests/gui/   test_ai_results_announced.cpp (new); test_verb_api_route_follows_limits.cpp, test_ai_change_announcement.cpp;
             tests that press the old keys
docs/        guides/engines.md, cli/README.md (keys)
```

**Structure Decision**: one shared function for the announcement; each window decides once, at the end of its result, whether it interrupts.

## Complexity Tracking

No violations.
