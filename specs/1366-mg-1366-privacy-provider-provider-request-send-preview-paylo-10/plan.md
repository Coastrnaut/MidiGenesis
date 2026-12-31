# Implementation Plan: Empty and cut-off replies are provider failures (MG-1366)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Built 2026-12-31. `normalizeResponse` gets one rule: a reply that ended without a word and without a tool call is
`response.empty`. The two network adapters tell it whether the request offered tools. `keyRingCostWithoutUsage` books the worst
case for it, `adviseFailure` and `messageWithRemedy` say what to do, and the editors keep `ctx.empty_reply`. The rule for cut-off
replies with text is not added (Clarifications 2026-12-31); `empty_reply_check ac03` guards what the callers do. AC-2 is the
check of MG-2153 under its ledger name.

## Technical Context

**Language/Version**: C++20. **Primary Dependencies**: mg_core. **Storage**: none. **Testing**: `tests/ai/empty_reply_check.cpp` (ac01, ac03), `reference_guard_check` (AC-2).
**Constraints**: scripted replies only. **Scale/Scope**: about 1.5 h.

## Constitution Check

- Qt-free core: all changes in mg_core. PASS.
- Honest results: an empty or half answer is never presented as an answer. PASS.
- Replay: recorded responses are not normalised again; MG-1128 and long-plan code unchanged. PASS.
- No metric rows, no GUI. PASS.

Post-design: PASS.

## Project Structure

```text
include/midigenesis/ai/resilience.h, src/ai/provider/resilience.cpp, src/ai/keys/key_ring.cpp
src/qt/claude.cpp, src/qt/llm.cpp, src/orchestration/contextual_actions.cpp
tests/ai/empty_reply_check.cpp, tests/core/CMakeLists.txt, tests/analysis/CMakeLists.txt (registrations)
```

## Complexity Tracking

None.
