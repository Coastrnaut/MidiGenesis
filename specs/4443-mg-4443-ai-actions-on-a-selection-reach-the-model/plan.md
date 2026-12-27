# Implementation Plan: Regenerate, Vary and Revise reach the connected model

**Branch**: `feat/mg-4443-actions-reach-the-model` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4443-mg-4443-ai-actions-on-a-selection-reach-the-model/spec.md`

## Summary

Only the request itself moves to a worker thread. Everything around it (consent, the record of the action, storing each answer, listing them) stays on the window's
thread, where it is today. While the worker waits for the answer, the window's thread goes on handling events, and now also keys and clicks. So the studio stays
usable and Cancel works. The action window shows what is asked, stops it, and asks before it closes; the studio asks the same question.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Widgets (studio only)

**Storage**: none new; the song's records keep their form

**Testing**: CTest, Qt Test in `mg_studio_tests` (offscreen). `tests/gui/test_mg4443_actions_reach_the_model.cpp` names the window's thread as `main()` does and
uses a stand-in server on 127.0.0.1 behind the studio's real transport

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: desktop application

**Performance Goals**: the window handles events while a request runs (it did not in the old design)

**Constraints**: `mg_core` stays Qt-free; nothing is sent by closing; no resend; the words of MG-4399 stay

**Scale/Scope**: 6 files in `src/gui`, one optional member in one struct of `mg_core`, 1 new test file, 2 tests adapted, 2 guide pages. `contextual_actions.cpp` is not
touched, so that it merges with the integration branch, where MG-4036 changes it

## Constitution Check

- I, II: no new tool; the core gets one optional callback and stays Qt-free. Pass.
- III: consent, limits, privacy and network checks are in the provider chain and before the action, as before; no fallback. Pass.
- IV: answers are checked and stored by the same code. Pass.
- V: the first test is written before the repair and must be red; planted faults show that the others can fail. A stand-in never counts as a real model. Pass.
- VI, VII: no claim, no text of a song or an answer in a question or a log. Pass.

After the design: no change, no violation.

## Design

`src/gui/off_ui_thread.h`: `runOffUiThread` gets a second argument, the events that are handled meanwhile. Its default leaves user input out, so its present callers
don't change.

`include/midigenesis/orchestration/contextual_actions.h`: `ContextProviderCall::onRequest(number, of, stop)`: a seam calls it just before each request with a way to end that
request. False: send nothing more. Empty: as today. New code `ctx.cancelled` for the requests that were not sent.

`src/gui/ai_connection.h/.cpp`:

- `contextReply` calls `onRequest` before each request and sends it with `runOffUiThread(..., AllEvents)`.
- `OneAtATime`, a small provider around the shared chain, for the actions and for "Compose with AI": a request waits for the other's end, and `cancel()` ends only a request that
  was sent through this object. The chain isn't made for two requests at once, and its `cancel()` ends whatever runs (see research.md).

`src/gui/context_action_dialog.h/.cpp`:

- `createCandidates()` stays one call that returns when the action has ended. Around `ContextActionService::create` it shows the progress row, turns the fields off and passes
  the seam on with `onRequest` set.
- `cancelRequest()`: the Cancel button. It ends the request and lets `onRequest` answer false from then on.
- `reject()` (Close button, Escape, window frame): asks when a paid request runs. After Stop the window closes when the action has ended and all answers are stored.
- `paidRequestRuns()`, `requestRuns()`, `stopForClosing()` and the signal `requestEnded(bool allStored)` for the studio's window.
- One action asks at a time: the asking window is known to all action windows of the program.

`src/gui/mainwindow.cpp`: `mayStopSessionRequest()` counts a running action like a request of the composer session, stops both, and closes when both have ended. When an answer was not
stored the studio stays open. MG-4441 extends the same function; the two changes belong together at the merge.

`docs/guides/ai-composer.md`, `docs/guides/quickstart.md`: progress, Cancel and closing.

Tests that acted on the thread of the request (`test_mg4400_earlier_answers_listed`, `test_mg4048_vary_keeps_paid`) do so on the window's thread now.

## Project Structure

### Documentation (this feature)

```text
specs/4443-mg-4443-ai-actions-on-a-selection-reach-the-model/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/action-window.md
└── checklists/
```

### Source Code (repository root)

```text
src/gui/off_ui_thread.h                               events while waiting
include/midigenesis/orchestration/contextual_actions.h   onRequest, ctx.cancelled
src/gui/ai_connection.h, ai_connection.cpp            the send on a worker, one at a time
src/gui/context_action_dialog.h, .cpp                 progress, Cancel, closing
src/gui/mainwindow.cpp                                closing the studio
tests/gui/test_mg4443_actions_reach_the_model.cpp     new
tests/gui/test_mg4400_earlier_answers_listed.cpp, tests/gui/test_mg4048_vary_keeps_paid.cpp   the stand-in's hook
tests/qt/CMakeLists.txt                               registrations
docs/guides/ai-composer.md, docs/guides/quickstart.md the guide
```

**Structure Decision**: the smallest part that must leave the window's thread leaves it. The records are written by one connection on one thread, as before.

## Complexity Tracking

None.
