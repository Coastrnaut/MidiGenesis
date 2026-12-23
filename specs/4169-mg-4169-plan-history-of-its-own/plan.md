# Implementation Plan: A long workspace keeps every plan readable (MG-4169)

**Branch**: `fix/recheck-rest-1` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`foldPlans` (src/orchestration/plan_editing.cpp:162) folds the plan history from `rd.events(kMaxPlanEventsScanned)`:
the newest 100,000 events of every kind in the store (store.h:379 "newest first"), filtered by subject afterwards. It
now reads `rd.eventsFor(workspace id)` (store.h:427, oldest first, all records of that subject) and folds the plan
revision and decision records from it in write order. A read error becomes `orch.plan.history_unreadable` with the
store's code and message; no partial list. `kMaxPlanEventsScanned` is removed from plan_editing.h (only foldPlans used
it). `PlanEditorPanel::refreshPlans` (src/gui/plan_editor_panel.cpp:438) shows a list error in the status line instead
of returning without a word. For AC-2 the memory store gets one test hook, `failSubjectReadsForTest()`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX (warnings are errors)

**Primary Dependencies**: mg_core (plan editing, memory store), mg_gui (plan editor panel), Qt Test offscreen

**Storage**: unchanged. Memory store: `subjectEvents` (store.cpp:472-477) walks the events in insertion order. SQLite:
`readEventsFor` (sqlite_store.cpp:1085, `WHERE subject = ? ORDER BY seq`, index `events_subject` from
0001_initial.sql:192). No schema change, no migration.

**Testing**: core step in tests/core_standalone/plan_editing_check.cpp (CTest `core.plan_editing`); user's way in a new
tests/gui/test_mg4169_long_plan_history.cpp (glob in tests/qt/CMakeLists.txt:550, CTest `test_mg4169_long_plan_history`).

**Target Platform**: Windows x64 of record; Linux and macOS compile the same code

**Project Type**: desktop studio plus Qt-free core

**Performance Goals**: one subject read per plan operation; 100,001 other records in a memory store stay under the
test's 300 s timeout (the fold only parses plan records)

**Constraints**: same order and results as before for small workspaces (AC-3); mg_core stays Qt-free

**Scale/Scope**: 4 source files, 2 test files

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: C++/CMake only |
| II Offline deterministic core | Pass: no network; the fold order is the write order |
| III Modular engines, safe integrations | Pass: no provider touched |
| IV MIDI correctness | Not affected |
| V Proportionate verification | Pass: user's-way panel test with a planted fault, plus the core check |
| VI Honest quality | Pass: an unreadable history is named, never shortened |
| VII Provenance, privacy | Pass: no data leaves the workspace; nothing is deleted |

Post-design re-check: pass.

## Design

1. **plan_editing.cpp foldPlans**:
   - `auto evs = rd.eventsFor(subject);`
   - on error: `orch.plan.history_unreadable`, message "the plan history of this workspace could not be read (<code>:
     <message>); no plan is listed until it can be read";
   - iterate `evs.value()` from the front (oldest first), keeping the subject check as a guard;
   - the rest of the fold is unchanged. The write transaction `w` in save, reject and alternative is a StoreReader and
     has `eventsFor` in both stores (store.cpp:487 macro in reader and transaction; sqlite_store.cpp:1141).
2. **plan_editing.h**: remove `kMaxPlanEventsScanned` (git grep: no other user). The error list in the PlanEditor
   comments gains `orch.plan.history_unreadable`.
3. **store.h / store.cpp**:
   - `MemoryWorkspaceStore::failSubjectReadsForTest()` sets `State::subjectReadsFailForTest`; it is copied into every
     later state, like the other test hooks; no product code calls it (only tests), so product reads are unchanged;
   - `eventsFor` in the reader and transaction macro returns `ws.store.io` "simulated subject read failure (test hook)"
     while it is set;
   - `events()` and all other reads are unchanged.
4. **plan_editor_panel.cpp refreshPlans**: on a list error, `showResult(message, false)` (status "Not done: ..."), and
   only the "(new unsaved plan)" row stays.

## Tests and planted faults

- **AC-1** (`test_mg4169_long_plan_history::longWorkspaceKeepsPlans`):
  - in a memory workspace, save plan A through the panel and reject it, then save plan B;
  - append 100,001 unrelated events in one store transaction: half with the workspace subject and a non-plan kind,
    half with no subject;
  - a new panel lists both plans (A rejected, B draft); opening A, editing and saving gives revision 2; A shows draft
    again.
  - Planted fault: restore `rd.events(100000)` in foldPlans; the panel lists no plan and the save fails, so the test
    fails.
- **AC-2** (`unreadableHistoryIsNamed`):
  - after `failSubjectReadsForTest()`, a new panel shows "Not done:" plus "plan history" in the status and only the
    new-plan row;
  - a save refuses with the same text, and the store event count is unchanged.
  - Planted fault: refreshPlans returning silently on error; the status assertion fails.
- **AC-3** (`smallWorkspaceUnchanged`): a short history (save, reject, save) lists the same names, statuses, revision
  counts and head hashes as computed by hand; core.plan_editing passes unchanged.
- **Core step** (plan_editing_check.cpp): the same 100,001-event case through PlanEditor (list, load, save, decision
  older than the window), plus `history_unreadable` on list, load and save with nothing stored.

## Project Structure

### Documentation (this feature)

```text
specs/4169-mg-4169-plan-history-of-its-own/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/plan-history.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/plan_editing.h   # remove kMaxPlanEventsScanned, error list
src/orchestration/plan_editing.cpp                 # foldPlans reads eventsFor(subject)
include/midigenesis/workspace/store.h              # failSubjectReadsForTest
src/workspace/store.cpp                            # State flag, eventsFor refusal
src/gui/plan_editor_panel.cpp                      # list error shown in the status line
tests/core_standalone/plan_editing_check.cpp       # core step
tests/gui/test_mg4169_long_plan_history.cpp        # user's way (new)
```

**Structure Decision**: existing modules only; no new library.

## Complexity Tracking

None.
