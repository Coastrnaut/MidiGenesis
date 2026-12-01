# Implementation Plan: MG-371 Cancellation semantics

**Branch**: worktree branch (spec dir `371-mg-371-cancellation-semantics`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

`include/midigenesis/orchestration/cancellation.h` / `src/orchestration/cancellation.cpp` (mg_core, Qt-free):

1. **Signal**: `CancellationSignal` wraps `std::stop_source`; `token()` returns a `std::stop_token`;
   `cancel()` returns whether this call made the request; `bindProvider(ai::ModelProvider&)` returns an RAII
   `std::stop_callback`-based registration that calls the provider's `cancel()` once (immediately if already cancelled).
2. **Waits**: `bool waitCancellable(std::stop_token, std::chrono::milliseconds)` - `std::condition_variable_any` wait
   interrupted by the token; returns true when cancelled (promptly), false after the full delay.
3. **Stream consumer**: `StreamOutcome consumeStream(std::stop_token, const std::function<std::optional<std::string>()>& next,
   ai::MessageStreamAccumulator& acc)` - feeds SSE chunks to `ai::SseDecoder` and the MG-175 accumulator, checks the
   token before each chunk and each event, stops at the first event after cancellation. Outcome: complete | failed |
   cancelled, with events consumed. Partial text is never returned as a result.
4. **Recording a cancelled stream**: `recordCancelledStream(journal, attempt, usage)` = MG-341
   `recordIncomplete(attempt, "stream.cancelled", usage)`.
5. **Session cancellation**: `SessionCanceller(song, sessions, journal, ids, clock)`:
   - `cancel(session, signal, actor, reason)`: person or system; idempotent (an existing record is returned); trips the
     signal; classifies the session's journal attempts (intent -> abandoned when the person cancels via MG-341
     `resolve(Abandon)`; dispatched -> in flight); writes one `session.cancel_record` event (`mg.cancel/1`: actor,
     reason, cancelled task ids, in-flight attempt ids, abandoned attempt ids, kept count); then `SessionService::cancel`.
   - `record(session)`: the stored record (or none).
   - `admit(session)`: refuses (`orch.cancel.cancelled`) after a record or when the session status is cancelled.

## Technical Context

C++20 `<stop_token>`, `<condition_variable>` (MSVC supports `condition_variable_any::wait_for(lock, stop_token, ...)`).
Dependencies: mg_core (session service, request journal, MG-175 stream accumulator, provider interface). Storage: one event;
no migration. Tests: `tests/unit/test_cancellation.cpp` (mid-stream with a scripted provider and scripted chunks, wait
with a thread, propagation to two providers, idempotence, retained work, in-flight flag, admission refusal, system vs
person cancel), `tests/workspace_qt/test_cancellation_sqlite.cpp` (record and pending decisions after reopen and
recovery), `tests/core_standalone/cancellation_check.cpp`.

## Constitution Check

| Principle | How | Result |
|---|---|---|
| No hidden duplicate charges | cancelled/in-flight requests stay MG-341 decisions; no automatic retry | Pass |
| Offline core | no network; scripted providers only | Pass |
| Durability | record event; journal states | Pass |

## Project Structure

```text
include/midigenesis/orchestration/cancellation.h
src/orchestration/cancellation.cpp
tests/unit/test_cancellation.cpp
tests/workspace_qt/test_cancellation_sqlite.cpp
tests/core_standalone/cancellation_check.cpp
docs/round3/research/mg-371-cancellation-semantics.md   (S685, S686; S070 and S680 also inform)
```
