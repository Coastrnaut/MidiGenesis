# Implementation Plan: MG-175 Streaming and cancellation

**Branch**: `main` (spec dir `175-mg-175-streaming-and-cancellation`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/175-mg-175-streaming-and-cancellation/spec.md`

## Summary

Qt-free core module `include/midigenesis/ai/stream.h` / `src/ai/stream.cpp`: `SseDecoder` (bounded,
fragment-safe, LF/CRLF/CR incl. CR-LF split across chunks, BOM) and `MessageStreamAccumulator` (documented
event flow; text and tool-input deltas; cumulative usage; ping/unknown ignored; error events typed;
`result()` successful only after `message_stop`; partial text preview-only). Single transport extension in
`src/qt/llm.cpp` (`GuardedHttpRequest::onChunk`, `idleTimeoutMs`, `shouldCancel`; result flags
`idleTimedOut`, `stoppedByReader`) - no new transport file. Claude adapter: `ClaudeConfig::stream`,
`streamIdleTimeoutMs`, `onPartialText`, `cancelRequested`; `buildMessagesBody(..., stream)`; streamed
results assembled by the accumulator. Provider settings: persisted `streaming` flag (off by default) and
the `providerStreaming` checkbox in the Models panel; `ModelManager::setStreamIdleTimeoutMs`. Studio:
Claude jobs pass the job cancel flag (`cancelRequested`); `planWithStructuredFallback` never falls back
after a cancellation. Test support: `MockHttpServer` streams chunks with delays/stalls.

## Technical Context

**Language/Version**: C++20, MSVC 2022 (/W4 /WX) | **Primary Dependencies**: mg::Json bounded parser, MG-167 contract, MG-168 adapter, MG-172 settings, MG-173 structured plan path
**Storage**: QSettings `providers/claude/stream` | **Testing**: `tests/unit/test_stream.cpp`, `tests/qt/test_streaming_claude.cpp`, `tests/gui/test_streaming_studio.cpp`
**Target Platform**: Windows x64 | **Constraints**: core Qt/network-free; one guarded transport; no real network; non-streaming path unchanged
**Scale/Scope**: 2 new core files; transport, adapter, settings, panel and studio edits; mock streaming; 3 new test suites

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| II Offline core | decoder/accumulator in mg_core without Qt/network | PASS |
| III Safe integrations | single transport; cancellation and bounded streams; offline fallback only, never after cancel | PASS |
| IV Bounded inputs | line/event/text/tool/total bounds; typed failures | PASS |
| V Test-first | red-phase log | PASS |
| VI Honest claims | mock streams only; real streaming MG-181 | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/ai/stream.h, src/ai/stream.cpp        # NEW (core)
include/midigenesis/qt/llm.h, src/qt/llm.cpp              # onChunk / idle / shouldCancel in guardedPostJson
include/midigenesis/qt/claude.h, src/qt/claude.cpp        # stream config and assembly
include/midigenesis/qt/providersettings.h, src/qt/providersettings.cpp   # streaming flag
src/gui/panels.h/.cpp, src/gui/mainwindow.cpp             # checkbox; job cancel -> provider
src/ai/structured.cpp                                     # no fallback after cancellation
tests/support/mock_http_server.h                          # chunked streaming
tests/unit/test_stream.cpp, tests/qt/test_streaming_claude.cpp, tests/gui/test_streaming_studio.cpp   # NEW
docs/security/threat-register.json (T12 cancellation evidence), docs/security/threat-model.md, docs/security.md
```

## Migration

New optional settings key `providers/claude/stream` (absent = off). `buildMessagesBody` gains a defaulted
`stream` parameter; `GuardedHttpRequest` gains defaulted members. Historical tests unchanged.

## Fixtures and oracles

Documented SSE sequences (official streaming page, 2026-11-30) as hand-written strings; oracle for
fragmentation: the unfragmented result; timing oracles with generous margins; score oracle:
`toJson(composition).dump()` before/after.

## Negative tests

idle stall; cancel mid-stream (callback and external provider cancel); early close; error event; HTTP
529 before streaming; protocol violations (order, index, name mismatch, non-JSON, open block at stop);
bounds; refusal stop reason; broken partial tool JSON.

## Research citations

Official streaming page (event flow, cumulative usage, ping, error events, unknown events, partial JSON,
error recovery) fetched 2026-11-30 (research.md).

## Gate

`test_stream`, `test_streaming_claude`, `test_streaming_studio`, historical adapter/LLM/studio/provider
suites, native Debug/Release and core gates; threat check clean.

## Complexity Tracking

None.
