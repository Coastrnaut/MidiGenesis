# Implementation Plan: One damaged preference entry does not block a task's preferences for good (MG-4175)

**Branch**: `fix/recheck-rest-1` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`scan()` (src/orchestration/preference_feedback.cpp:29-58) returns `orch.preference.record` at the first stored choice
it cannot read, also one before a reset, and `resetPreferences` (122-123) scans first, so a single damaged entry blocks
every reader and the reset of that task for good. The scan instead collects damaged entries of the current window
(after the latest reset) with a reason and leaves them out; a reset clears them like the readable ones. Reset is
accepted when the window has readable or damaged entries and records the damaged count. The summary and the panel name
the damaged entries. A failure to read the store still fails.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel only
**Primary Dependencies**: mg_core (orchestration preference feedback), the GUI panel
**Storage**: append-only workspace events; the reset payload gains `retired_damaged` only when above 0
**Testing**: core.preference_feedback (tests/core_standalone/preference_feedback_check.cpp, its damaged step changes to the
new behaviour); the person's way: new tests/gui/test_mg4175_damaged_preference.cpp (CTest test_mg4175_damaged_preference,
found by the tests/gui glob), offscreen
**Target Platform**: Windows x64 of record; Linux and macOS compile the same code
**Project Type**: Qt-free core library plus Qt Widgets panel
**Performance Goals**: unchanged (one scan)
**Constraints**: mg_core without Qt; old payloads and resets unchanged; nothing deleted
**Scale/Scope**: 3 source files, 2 test files

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: no network, the scan stays in event order |
| III Safe integrations | Pass: no provider |
| IV Musical integrity | Pass: candidates and music untouched |
| V Proportionate verification | Pass: offscreen panel test with planted fault plus core step |
| VI Honest quality | Pass: damaged entries are named, never silently dropped |
| VII Provenance, privacy | Pass: append-only; local only |

## Design

1. **include/midigenesis/orchestration/preference_feedback.h**
   - `struct DamagedPreference { std::string id; std::string reason; };`
   - `PreferenceReset::retiredDamaged` (count).
   - `PreferenceSummary::damaged` (the damaged entries left out).
   - `Result<std::vector<DamagedPreference>> damagedPreferences(song, task)`: the damaged entries after the latest reset,
     oldest first.
2. **src/orchestration/preference_feedback.cpp**
   - `Scan` gains `damaged`. A preference event that is not JSON, not an object, of another schema or with an unknown
     choice is added to `damaged` with its reason instead of failing. A reset event records `retired` and
     `retiredDamaged` (the window counts) and clears both lists.
   - `resetPreferences`: `orch.preference.noop` only when both lists are empty; payload `retired_damaged` only when above 0;
     the returned reset carries both counts.
   - `preferenceSummary`: `damaged` filled; the text gains " N stored choice(s) could not be read and are left out:
     <ids>." only when N > 0.
   - Store read failures return their own error as today.
3. **src/gui/preference_feedback_panel.{h,cpp}**
   - `refresh()`: after the choices, one line "Left out: N stored choice(s) of this task could not be read (<ids>)." when
     N > 0; a member keeps the number of real choices for the reset question.
   - `reset()`: the status adds " and N damaged entr(y/ies)" when the reset retired any; the question counts real
     choices plus damaged entries.

## Tests and planted faults

- **AC-1 / AC-2 / AC-3 person's way** (`test_mg4175_damaged_preference`, offscreen, the panel as in
  test_preference_feedback_panel):
  - two readable choices and one damaged entry (unknown choice "maybe") of the task, one damaged entry of another task:
    the list has the 2 choice lines and 1 line naming the damaged id; the summary counts 2 choices and names the id; the
    other task's id is not named;
  - a new choice is recorded and counted (3);
  - confirmed reset: status names 3 choices and 1 damaged entry; list empty; summary has 0 choices and names nothing;
  - only a damaged entry after a reset: the reset is accepted and the entry is no longer named;
  - the store's event count grows only by the reset records, and the damaged entry is still stored.
  - Planted fault: the present scan (fail at the first damaged entry). The list then shows "Choices could not be read"
    and the reset says "Not reset", so the first assertion fails.
- **Core** (`core.preference_feedback`): the existing damaged step now asserts the entry is left out and named
  (`damagedPreferences` returns its id and reason, `preferenceSummary` names it), reset is accepted and retires it, and
  a later choice counts; a damaged entry before a reset is not named.
- **SC-005**: the existing steps of core.preference_feedback, core.preference_loop, core.section_preference and the panel
  test are unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/4175-mg-4175-damaged-preference-event/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/preference-damage.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/preference_feedback.h   # DamagedPreference, counts, damagedPreferences
src/orchestration/preference_feedback.cpp                 # scan, reset, summary
src/gui/preference_feedback_panel.h, .cpp                 # damaged line, reset status
tests/core_standalone/preference_feedback_check.cpp       # damaged step
tests/gui/test_mg4175_damaged_preference.cpp              # person's way (new)
```

**Structure Decision**: existing modules only.

## Complexity Tracking

None.
