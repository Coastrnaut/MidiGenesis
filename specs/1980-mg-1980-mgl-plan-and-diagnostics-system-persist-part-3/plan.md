# Implementation Plan: every plan repair turn keeps its codes and rejected text (MG-1980)

**Branch**: `feat/spec-ahead-8` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

When the plan flow decides to send a repair request, the request event it already records (`recordRequest`, turn n+1)
also records the rejected turn n: an optional `rejected` object with the turn number and the refusal codes, plus the
top-level `localOnlyDraft` field naming a draft blob that holds the rejected text, written in the same transaction. The
top-level field is what the portable-archive scrub already keys on, so archives leave the text out with no store change.
The attempt view gains `rejectedTurns`, built from those request events and from the final refused result (today's
`localOnlyDraft` and reasons). The CLI studio song JSON lists them under an optional `rejected_turns` key.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (src/orchestration, workspace service interfaces); CLI src/cli/studio
**Storage**: plan request events (`plan.llm.request`) get two optional payload keys; one draft blob per rejected turn
**Testing**: CTest `ai.repair_turn_record` (core program, scripted mock providers); archive case added to the existing
Qt workspace test `test_refused_plan_archive`
**Target Platform**: Windows x64 (Linux/macOS dev)
**Project Type**: desktop app with Qt-free core
**Constraints**: request digests and repair prompts unchanged; old events read as before; no provider calls in tests
**Scale/Scope**: about 2.5 h

## Real code read

- src/orchestration/llm_song_plan.cpp:787 `recordRequest(song, ids, at, attempt, turn, digest, briefHash, who, continuation)`
  writes the `plan.llm.request` event in its own transaction; the repair branch (~line 910-928) calls it for turn
  `ask.turn + 1` after `checkLlmPlanReply` failed, with `check.reasons` and `check.sentMgl` at hand
  (`check.sentMgl`: "the text as the AI or the person wrote it", llm_song_plan.h:238).
- The refused branch (~line 929-934) keeps `out.refusedMgl` and `out.reasons`; `storeResult` (~line 945-985) writes
  `localOnlyDraft` = draft content hash and the Draft blob in the result event's transaction (`keepRefused`).
- The attempt view reader (~line 1120-1200) groups events by attempt; `readKept` reads `localOnlyDraft` into
  `refusedMgl`/`refusedMglMissing` for result and person-repair events only. Request events only count `requests` and
  fill provenance, so a `localOnlyDraft` key on them does not touch `refusedMgl`.
- src/workspace_qt/sqlite_store.cpp:2187 the archive scrub deletes draft blobs named by `$.localOnlyDraft` on any event
  (not referenced by a checkpoint) — the request event's new top-level key is covered without a store change.
- `kMaxLlmPlanRepairTurns = 1` (llm_song_plan.h:64); the reader handles any number of turns.
- src/cli/studio/studio_song.cpp:300 `planJson(const orch::PlanAttemptView&, source)` prints divergences, flags, repair.
- Tests: tests/refused_plan.cmake registers `core.refused_plan` (mg_core) and the Qt test `test_refused_plan_archive`
  (tests/workspace_qt/test_refused_plan_archive.cpp); the new test is registered beside them.

## Constitution Check

- Qt-free core: the change and the main test are mg_core; the archive case lives in the existing Qt store test. PASS
- Stored projects replay unchanged: both keys optional; missing = no earlier rejected turns. PASS
- No provider calls in tests; mocks never count as real models. PASS
- Privacy: rejected text is local-only, scrubbed from portable archives by the existing rule; the CLI prints hashes, not
  text. PASS
- No silent resend: recording happens before the repair send, as the request record does today. PASS
- No metric row, no CHART change, no grammar change, no diagnostic code. PASS

## Project Structure

```text
include/midigenesis/orchestration/llm_song_plan.h   PlanRejectedTurn, PlanAttemptView::rejectedTurns
src/orchestration/llm_song_plan.cpp                 recordRequest optional rejected turn; reader; final turn from the result
src/cli/studio/studio_song.cpp                      rejected_turns key
tests/core_standalone/repair_turn_record_check.cpp  new
tests/refused_plan.cmake                            register ai.repair_turn_record
tests/workspace_qt/test_refused_plan_archive.cpp    repair-turn archive case
tests/r6/end_user_paths/honesty-reasons.json        honesty entry
```

## Complexity Tracking

None.
