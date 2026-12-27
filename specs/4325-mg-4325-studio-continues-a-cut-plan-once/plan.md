# Implementation Plan: The studio finishes a plan that was cut at the length limit once

**Branch**: `feat/mg-4325-studio-continues-a-cut-plan-once` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

Planned again on 2026-12-23 through the Spec Kit skills; every cited line was read again in this version (two references corrected: `budget.h` lines, `planWithFallback`).


Compose with AI switches on MG-1128's single continuation for its plan request, checks both worst cases against the connection's limits before the first send, words the
continuation and a second cut in their own sentences, and the Generate > Compose route stops at a cut answer instead of resending it.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets in `src/gui`, Qt-free in `src/ai` and `src/orchestration`. **Dependencies**: none new. **Storage**: the cut part in the existing "Kept AI plans" folder (MG-4802); no new format (MG-1128 already
records `continuationTurns` and the continuation request). **Testing**: `mg_studio_tests` offscreen with the scripted test provider; `mg_tests` for `requestPlan`.
**Platform**: Windows x64; Linux and macOS as today. **Project Type**: desktop program. **Scale**: one flow, one connection, one planner function.

## Constitution Check

- Offline default, consent: the continuation goes through the same consented chain; no new provider, no switch; offline is offered, never taken silently. Pass.
- No automatic resend of an uncertain request: a continuation is a new recorded request after a whole answer, never a resend; an unknown continuation is not sent again. Pass.
- Spend: the person is asked before each continuation; no stored yes. Both worst cases are checked before the first send, and the continuation again before the question. Pass.
- A paid answer is durable before anything else happens to it (MG-4802's store, no new one). Pass.
- Texts sent to an AI: the continuation text is MG-1128's constant; nothing else changes. Pass.
- Qt-free core: `src/ai` and `src/orchestration` changes carry no Qt. Pass.

Checked again after the design: no change.

## Design (2026-12-26: the question comes first; it replaces "continue by itself")

0. MG-4740 gave the planner `setNextRequestCheck`, which it asks before a further request is recorded. `AiSongFlow::onReply` uses it: for a cut answer it stores what
   arrived through `setAnswerKeeper` (the window's `PlanAnswers`, MG-4802), looks at the room (`reserve`), asks through `setContinuationAsk` (a yes/no box, No is the
   default) and then looks at the locks and the person's Cancel again. One "no" from any of them ends the attempt as a cut answer; no request is recorded.
   After a proposal the kept entry is marked as used. The question holds no state: a restart finds the entry, never a pending request.

1. `AiSongFlow::Connection` gains `precheck` (a function from the planned requests to an optional refusal text) and `reserve` (MG-1128's callback). `StudioAiConnection::
   songConnection` fills both from the chain's budget (`BudgetedProvider::precheckPlan(plan, 1)`, `include/midigenesis/ai/budget.h:332`, and `planPrecheckGate`, `budget.h:293`).
2. `AiSongFlow::askForPlan` (`src/gui/ai_song_flow.cpp:167`): after `begin`, it builds the worst-case continuation of the first request (the request plus the cut answer at
   the full limit plus the continue turn) and calls `precheck` with both. Covered: `planner_->setContinuation({true, reserve})`. Not covered: `setContinuation({false, {}})`
   and the status before the send gets the "cannot be continued" sentence. Nothing else in the request changes.
3. `AiSongFlow::onReply` (`ai_song_flow.cpp:251`): when the step is `NeedsRepair` and `ask_->continuation` is set, the continuing sentence of
   [contracts/words.md](contracts/words.md) is shown instead of the repair sentence.
4. `AiSongFlow::showOutcome` `ProviderFailed` (`ai_song_flow.cpp:308`): for `provider.max_tokens` the cut sentence (once or twice, from the attempt's `continuationTurns`),
   for `budget.tokens` with reason `continuation` the reservation sentence; both through `announceFallback`, so offline is offered.
5. `StudioAiConnection::planLimitsText` (`src/gui/ai_connection.cpp:434-444`): "One repair request may follow." becomes the sentence of words.md that names the continuation.
6. `ai::ProviderResponse` (`include/midigenesis/ai/ai.h:60`) gains `bool cut = false`, set by the provider chain's plan adapter when the stop reason is the length limit.
   `ai::requestPlan` (`src/ai/ai.cpp:315`) stops at a cut answer without a further send, with the error `plan.cut` and a message naming the limit; `planWithFallback`'s note
   (`ai.cpp:350` onward) says so.

## Same place, other ids

- MG-3985 and MG-3988 change `approvePlan` in `ai_song_flow.cpp` (another function); no overlap with `askForPlan`, `onReply`, `showOutcome`.
- MG-4068 adds the whole-action check for other actions with several requests; it may later take over step 1's `precheck`. Built in either order.
- MG-4314, MG-4379, MG-4227 (passed) word other failures in `onReply`; their sentences stay.
- MG-1128 (passed): not edited.

## Project Structure

```text
src/gui/ai_song_flow.h, .cpp          Connection fields, askForPlan, onReply, showOutcome, setAnswerKeeper, setContinuationAsk
src/gui/mainwindow.h, .cpp            the keeper and the question for the flow; the entry marked as used
src/gui/ai_connection.cpp             songConnection, planLimitsText
include/midigenesis/ai/ai.h           ProviderResponse::cut
src/ai/ai.cpp                         requestPlan stops at a cut answer
src/qt/provider_factory.cpp, src/qt/llm.cpp   set cut (ProviderChain::complete, OpenAiCompatibleProvider::complete)
tests/gui/test_ai_song_flow_cut_plan.cpp   new GUI test
tests/ai/ (existing requestPlan test file)  cut case
tests/qt/CMakeLists.txt               registration
docs/guides/ai-composer.md            the plan request paragraph
```

## Complexity Tracking

Nothing to justify.
