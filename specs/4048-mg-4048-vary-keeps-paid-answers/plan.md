# Implementation Plan: 'Vary with AI' keeps every answer that was already paid for

**Branch**: `fix/recheck-studio-1` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4048-mg-4048-vary-keeps-paid-answers/spec.md`

## Summary

The contextual AI actions (Regenerate, Vary, Revise with the connected model) send 1 to 8 requests one after another
through `StudioAiConnection::contextReply` (src/gui/ai_connection.cpp). Today the answers are collected in memory and
judged and stored by `ContextActionService::create` (src/orchestration/contextual_actions.cpp) only after the last one;
the first failure returns an Error, so every earlier answer is dropped and the record says `requests 0`.

The change turns "send all, then store" into "send, store, send":

1. `ContextProviderCall` gains an optional per-answer callback `onAnswer(roleResult, servedModel) -> Status`. The
   service sets it to the same judge-and-store step it runs today after the reply. A seam that calls it hands over each
   answer before it sends the next; a non-ok Status (the store failed) stops the seam at once.
2. `ContextProviderReply` gains `delivered` (answers already handed to `onAnswer`) and an optional `failure` (code and
   message of the request that ended the action early).
3. `contextReply` calls `onAnswer` after each good answer; at a failed, cut-off or malformed reply it stops and returns
   the reply with `failure` and the real request count; an Error only when no route exists (nothing sent).
4. The service records the requests really sent; the outcome is `stored` when at least one candidate was stored, with
   the ending failure in the new `failure` field of the `context.result` record; `failed` with that code when none.
   `ContextActionView` gains `failure`; `stateText()` names it.
5. The studio dialog's status says "N of M alternatives stored; the rest stopped: <failure>" when the action ended early.

Seams that ignore `onAnswer` (tests, other hosts) keep working: answers after `delivered` are judged after the reply
as today.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)

**Primary Dependencies**: Qt 6 Widgets (studio only); mg_core and orchestration are Qt-free

**Storage**: the song workspace (candidates, events) through `storeIngestedCandidate` and `ContextActionService::append`

**Testing**: CTest; Qt Test offscreen for the studio test; a Qt-free core check for the service

**Target Platform**: Windows x64 (record), Linux and macOS development

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: none new (one extra function call per answer)

**Constraints**: no provider call or spend outside MOCK tests; nothing resent; new-songs-only record field

**Scale/Scope**: 4 product files, 2 tests

## Constitution Check

- I Native toolchains: unchanged. PASS
- II Local-first, deterministic core: the service change is in Qt-free orchestration; offline route untouched. PASS
- III Optional integrations safe: the provider route keeps consent, budget, audit; no silent fallback; no resend. PASS
- IV MIDI correctness: candidates are judged by the existing role-result ingest. PASS
- V Proportionate verification: a person's-way studio test, a core check, one planted fault. PASS
- VI Honest claims: the record counts requests really sent. PASS
- VII Provenance and privacy: provenance per candidate as today (served model per answer). PASS

## Project Structure

### Documentation (this feature)

```text
specs/4048-mg-4048-vary-keeps-paid-answers/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/context-provider-seam.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/contextual_actions.h   # ContextProviderCall.onAnswer, ContextProviderReply.delivered/failure, ContextActionView.failure
src/orchestration/contextual_actions.cpp                  # store per answer, record requests and failure
src/gui/ai_connection.cpp                                 # contextReply: send, hand over, stop at failure
src/gui/context_action_dialog.cpp                         # status "N of M stored" and the failure
tests/core_standalone/mg4048_context_answers_kept.cpp     # Qt-free: seam with onAnswer, store failure stops, records
tests/gui/test_mg4048_vary_keeps_paid.cpp                 # person's way: studio window, MOCK Claude adapter, dialog
```

**Structure Decision**: existing modules only. The dialog change is a small block in `createCandidates`
(src/gui is slot 8's area; the change is one status branch of this dialog, kept in its own helper).

## Complexity Tracking

None.
