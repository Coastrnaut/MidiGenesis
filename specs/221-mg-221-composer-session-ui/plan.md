# Implementation Plan: MG-221 Composer session UI

**Branch**: `worktree-agent-ac14d72a933857341` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

This feature adds `src/gui/composer_session.h/.cpp` (mg_gui, Qt Widgets) with `ComposerSessionPanel`:

- **Starting a session**: start from a brief or from the plan supplier (the MGL plan panel). Each start creates its own
  MG-202 `CompositionState` and MG-218 `Coordinator`.
- **Running**: `QtConcurrent::run` plus a `QFutureWatcher`, so the session runs off the GUI thread.
- **Display**: tables and labels are refreshed after each run and after each decision.
- **Approve and reject**: both go through the state. An approval replaces the composition with
  `StudioDocument::setComposition`, which is one undo step. After each decision the panel calls `refresh()`, and it
  continues the run when the plan has just been decided.
- **Provider access**: the provider comes from a supplier and is gated as follows:
  - a provider that requires consent is wrapped in `qt::ConsentGatedProvider`;
  - the grant is checked with `qt::ConsentStore::grantFor`;
  - when there is no grant, the prompter is asked (default: `ConsentDialog`).

`MainWindow` changes:

- a "Composer session" dock;
- the accessor `composerSession()`;
- the plan supplier, which returns the MGL panel's text;
- the provider supplier: for a Claude selection it uses the Models panel's configuration with the window's consent
  epoch; for an approved local endpoint it uses that endpoint.

Core change: `Coordinator::run()` now checks cancellation before the awaiting-approval branch, so a session waiting
for plan approval can be cancelled. A test in `test_orch_coordination` covers this.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX, Qt 6 Widgets and Concurrent (mg_gui)

**Primary Dependencies**:

| Dependency | Used for |
|---|---|
| MG-218 coordinator | the session itself |
| MG-202 state | staging, approval and rejection |
| MG-171 consent | the consent store, gate and dialog |
| MG-172 provider settings | the provider the studio supplies |

**Storage**: none. The consent store is per user; tests use a temporary file.

**Testing**: QtTest `tests/gui/test_composer_session.cpp`. Every case runs offscreen and nothing is ever shown on
screen:

- accessible names on every control;
- the offline journey from the MGL plan: run, tables, approve with an undo step, re-staging, refusals;
- the brief journey: the plan is approved, then the session continues;
- reject;
- cancel while the plan awaits approval;
- the missing-plan refusal;
- the mock remote journey with consent denied: zero requests, offline;
- the mock remote journey with consent granted: bounded requests, labelled mock, budget line;
- the provider-unavailable case;
- the dock in `MainWindow`, constructed but not shown.

**Target Platform**: Windows x64 native

**Project Type**: desktop GUI

**Performance Goals**: an offline session on the fixture completes in well under a second; the GUI thread never blocks
on a role.

**Constraints**:

- offline by default;
- no network object is created without consent;
- no dialogs in tests;
- nothing applied without approval.

**Scale/Scope**: 2 GUI files, 2 MainWindow edits, 1 small coordinator change, 1 GUI test suite, docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: core logic stays in mg_core; offline default |
| III Modular engines, safe integrations | Pass: MG-171 consent gate; MG-202 approvals |
| IV MIDI correctness | Pass: score replaced only by approved state snapshots |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-221/red-phase-build.log` |
| VI Honest quality | Pass: mock providers labelled as protocol tests |
| VII Provenance | Pass: no external source needed (register: internal Qt presentation) |

Post-design re-check: pass.

## Project Structure

```text
src/gui/composer_session.h, src/gui/composer_session.cpp  # new panel
src/gui/mainwindow.h, src/gui/mainwindow.cpp              # dock, accessor, suppliers
src/orchestration/coordinator.cpp                         # cancel before awaiting-approval
tests/gui/test_composer_session.cpp                       # new
tests/unit/test_orch_coordination.cpp                     # + cancelWhileAwaitingPlan
docs/guides/composer-session.md                           # new user guide
docs/research/round2-musical-intelligence.md              # + MG-221 note
```

## Complexity Tracking

None.
