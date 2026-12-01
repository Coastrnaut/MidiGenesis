# Implementation Plan: MG-460 Task next action

**Branch**: `worktree-agent-a7f7444ad5f4fe8bf` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Core (`include/midigenesis/orchestration/next_action.h`, `src/orchestration/next_action.cpp`, mg_core): the read-only
function `nextAction(song, sessions, journal, session)`. It loads the MG-359 session view. It computes the MG-358
readiness report over the stored states and turns every blocked task into a waiting reason that lists each unfinished
prerequisite with its state. It counts done, unfinished and total tasks. It then applies the precedence of FR-003:
- closed;
- the session's MG-341 pending decisions;
- resume (MG-459 controls state: Resume available while the run is not started);
- done;
- plan approval (MG-367 `planChoiceFor` with `planDigest`; guided and collaborative);
- milestones (MG-368 status, collaborative);
- start (MG-459);
- waiting approval, uncertain and failed tasks;
- milestone review;
- the first ready task in topological order, inside an open milestone. When the run is not running this is reported
  as blocked with that reason. An already ready task, a running task and an interrupted task follow in that order.
- blocked, with the first waiting reason.

It writes nothing.

GUI (`src/gui/next_action_card.{h,cpp}`): `NextActionCard` with a headline label (prefix "Your step:" for the person's
steps, otherwise "Next:"), a counts label and a waiting-task list with accessible names. The headline is keyboard
focusable, and its accessible description equals its text.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the card
**Dependencies**: MG-358 readyTasks/topologicalOrder, MG-357 states, MG-359, MG-367, MG-368, MG-341, MG-459
**Testing**: `core.next_action` (Qt-free; step-by-step scenario with the MG-358 readiness oracle, unknown request,
reopen, collaborative milestones, honesty regex over every text, event count unchanged by reads);
`test_next_action_card` (offscreen, SQLite, reopen in a new store instance)

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| VI Honest | Pass: counts only; checked by a regex over all texts |
| V Test-first | Pass |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/next_action.h, src/orchestration/next_action.cpp
src/gui/next_action_card.h, src/gui/next_action_card.cpp
tests/core_standalone/next_action_check.cpp, tests/gui/test_next_action_card.cpp
docs/round3/research/mg-460-task-next-action.md
```

## Complexity Tracking

None.
