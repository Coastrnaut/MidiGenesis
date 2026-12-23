# Implementation Plan: A later answer that can't be stored doesn't hide the earlier ones (MG-4400)

**Branch**: `fix/studio-kept-answers` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

1. `ContextActionService::create` no longer returns at once when storing an answer fails. When something was kept before, it goes on to the
   hand-over with the storing failure as the reason why the action ended early. When nothing was kept it returns the failure, as today.
2. The hand-over (list the answers in Approvals, write the action's result) becomes a function of its own, `finish()`. When it can't be
   written, `create` returns `ctx.kept_unlisted` and gives the caller what is needed to try it again.
3. The window (`ContextActionDialog`) says what was kept. "Open approvals" runs the hand-over again first when it is still due.

## Technical Context

**Language/Version**: C++20; src/orchestration (Qt-free) and src/gui (Qt 6 Widgets).
**Primary Dependencies**: none new.
**Storage**: the action's result event gets two optional fields (data-model.md); older records read as before.
**Testing**: tests/gui/test_mg4400_earlier_answers_listed.cpp (the studio window, its Vary window and buttons, a scripted stand-in AI);
tests/core_standalone/mg4400_earlier_answers_check.cpp for the record and the cases a window can't reach.
**Target Platform**: Windows, Linux, macOS.
**Performance Goals**: none; the hand-over is two writes.
**Constraints**: a locked song file makes each write wait for the store's time limit, so the hand-over is tried once by the action and once
per press.
**Scale/Scope**: at most 8 alternatives per action.

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| No automatic resend | the hand-over has no connection to a model | PASS |
| Qt-free core | the new code in src/orchestration uses no Qt | PASS |
| Durable workspace, person decides | answers wait for approval; the song doesn't change | PASS |
| Honest messages | "Not created" only when nothing was stored; the lost answer is named | PASS |
| Verification | red test first; one planted fault per behaviour | PASS |

Post-design re-check: PASS.

## Project Structure

```text
specs/4400-mg-4400-earlier-answers-listed/
  spec.md plan.md research.md data-model.md quickstart.md contracts/earlier-answers.md checklists/ tasks.md
include/midigenesis/orchestration/contextual_actions.h   UnfinishedAction, finish(), two view fields
src/orchestration/contextual_actions.cpp
src/gui/context_action_dialog.h/.cpp
tests/core_standalone/mg4400_earlier_answers_check.cpp, tests/ai_actions.cmake
tests/gui/test_mg4400_earlier_answers_listed.cpp, tests/qt/CMakeLists.txt
docs/guides/ai-composer.md
```

**Structure Decision**: the rule lives in the core, so every caller gets it; the window only words it.

## Complexity Tracking

None.
