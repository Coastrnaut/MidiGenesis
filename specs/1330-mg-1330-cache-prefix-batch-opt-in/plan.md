# Implementation Plan: Cached stable prompt prefix and opt-in batch route

**Branch**: `feat/g-privacy` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1330-mg-1330-cache-prefix-batch-opt-in/spec.md`

## Summary

`StructuredRequest` gains `bool cachePrefix = false`. `buildMessagesBody` (src/qt/claude.cpp), when it is set and there
is a system prompt, sends `system` as `[{"type":"text","text":...,"cache_control":{"type":"ephemeral"}}]`, and adds the
same mark to the last tool. `requestHash` adds `"cache_prefix": true` only when set. A new Qt-free decision
`mg::ai::decideBatchRoute(BatchRouteInput)` (include/midigenesis/ai/batch_route.h, src/ai/provider/batch_route.cpp) checks
opt-in, consent and the caps (spent totals + preflight estimate against each non-zero limit; cost cap without a known
cost refuses). One core test program (backlog.cap_0044.ac01) and a Qt test of the body (test_cache_prefix_body).

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (provider.h, budget.h, audit), mg_qt (claude.cpp)

**Storage**: none

**Testing**: `backlog.cap_0044.ac01_cache_prompt_prefix_offer_batch_rout` (mg_core_tests program batch_route_check),
`test_cache_prefix_body` (mg_qt_tests), existing `test_claude_messages`, `core.provider_ops`

**Target Platform**: Windows x64 record; Linux/macOS dev

**Project Type**: desktop app + core library

**Performance Goals**: n/a

**Constraints**: option-off bytes and hashes unchanged; mg_core Qt-free; no network

**Scale/Scope**: 5 source files, 2 tests

## Constitution Check

I PASS. II PASS (decision in mg_core, Qt-free). III PASS (offline default and consent unchanged; refusal before send, no
silent switch). V PASS (planted inputs). Post-design: PASS.

## Project Structure

```text
include/midigenesis/ai/provider.h        cachePrefix
include/midigenesis/ai/batch_route.h     new
src/ai/provider/batch_route.cpp          new
src/ai/consent/audit.cpp                 requestHash
src/qt/claude.cpp                        cache marks
tests/core_standalone/batch_route_check.cpp, tests/qt/test_cache_prefix_body.cpp, tests/privacy_provider.cmake
```

**Structure Decision**: decision in core next to the budget; the adapter only marks bytes.

## Complexity Tracking

None.
