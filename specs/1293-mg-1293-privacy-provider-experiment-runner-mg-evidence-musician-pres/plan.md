# Implementation Plan: Length-stop messages that state reasoning only when it was reported

**Branch**: `feat/w1-g001-provider` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

`ai::TokenUsage` gains `reasoningReported` (false = the provider gave no breakdown). The OpenAI-compatible adapter sets
it when its usage carries `completion_tokens_details.reasoning_tokens`. The shared normalisation (`normalizeResponse`)
keeps the typed reason of a no-answer cut-off (`response.truncated`, limit exceeded, stop reason max_tokens) and builds
its message from the usage: known breakdown -> the counts; unknown -> "did not report", no cause asserted.
`adviseFailure` for `response.truncated` recommends raising the output limit without naming a cause. Every surface
(studio, `mg_evidence` cells, CLI) shows these strings.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core `ai` module (Qt-free); the Qt OpenAI-compatible adapter (src/qt/llm.cpp) sets the mark
**Storage**: none (no record schema change)
**Testing**: `backlog.cap_0007.ac01_length_stop_reasoning_breakdown` (mg_core_tests); existing test_resilience,
test_local_compatible and test_streaming_claude keep passing
**Target Platform**: all three
**Constraints**: Qt-free core; messages carry no prompt, reply or credential text
**Scale/Scope**: one field, two functions, one adapter line, one test

## Constitution Check

- Principle II (Qt-free core): pass; the logic is in the core ai module.
- Principle VI (honest quality, no unsupported claims): pass; this is its purpose.
- Principle VII (privacy, redacted logs): pass; only counts are added to messages.

Re-check after design: pass.

## Project Structure

```text
include/midigenesis/ai/provider.h               # TokenUsage::reasoningReported
src/ai/provider/resilience.cpp                  # normalizeResponse message, adviseFailure remediation
src/qt/llm.cpp                                  # sets reasoningReported
tests/ai/length_stop_reason_check.cpp           # new
tests/core/CMakeLists.txt                       # registration (beside the ai checks)
tests/qt/test_local_compatible.cpp              # adapter: reported breakdown reaches the message
```

## Phase 0/1 artifacts

[research.md](research.md), [data-model.md](data-model.md), [contracts/length-stop.md](contracts/length-stop.md),
[quickstart.md](quickstart.md)
