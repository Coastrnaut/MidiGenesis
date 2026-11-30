# Tasks: MG-175 Streaming and cancellation

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/streaming-api.md, quickstart.md
**Tests**: required (constitution §V): tests written and seen failing before `stream.h` and the transport change exist.

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-175/` for the red-phase log and gate evidence
- [X] T002 Add chunked streaming to `tests/support/mock_http_server.h` (`chunks`, `chunkIntervalMs`, `holdOpenAfterChunks`, `chunksWritten`; no Content-Length, closes unless held open)

## Phase 2: Foundational tests (red first)

- [X] T003 [P] Write `tests/unit/test_stream.cpp`: decoder basics (comments, id/retry, multi-line data, leading space, BOM); fragmentation 1/2/3/5/7/13/64-byte pieces identical results; LF/CRLF/CR variants incl. CR at chunk end; tool input JSON parsed at block stop (broken JSON -> `stream.malformed`); cumulative usage replaced; incomplete streams -> `stream.incomplete` with no text but a preview; error event -> overloaded retryable, preview cleared; unknown events/deltas and thinking/signature ignored, pings counted; protocol violations (before start, bad index, name mismatch, non-JSON, open block at stop); bounds (line "1 MiB" default; custom 64; text bound); refusal in stream (FR-001..FR-003, FR-008, SC-001)
- [X] T004 [P] Write `tests/qt/test_streaming_claude.cpp` (127.0.0.1 mock, fake key): fragmented stream assembled with previews, `"stream": true` and accept header; idle stall -> `provider.stream_idle` < 3 s; cancellation after first preview -> cancelled < 1.5 s, fewer chunks sent; `cancel()` while stalled; error event; early close; HTTP 529 before streaming; structured plan over a stream (FR-004, FR-005, SC-002, SC-003)
- [X] T005 [P] Write `tests/gui/test_streaming_studio.cpp`: streaming setting persisted with accessible checkbox; cancel mid-stream -> job cancelled, score byte-identical; stall -> offline fallback labelled algorithmic with `provider.stream_idle` in the note; complete stream -> model plan applied, labelled nondeterministic (FR-006, FR-007, SC-003)
- [X] T006 Build Debug and record the failing output to `.autonomy/evidence/MG-175/red-phase-build.log`

## Phase 3: User Story 1 - Assemble fragmented streams (P1) MVP

- [X] T007 [US1] Create `include/midigenesis/ai/stream.h` / `src/ai/stream.cpp`: `SseDecoder`, `StreamLimits` ("maxTotalBytes 8 MiB", "maxBlocks 256", "maxTextBytes 4 MiB", "maxToolInputBytes 1 MiB"), `MessageStreamAccumulator` (FR-001..FR-003)

## Phase 4: User Story 2 - Stop safely (P1)

- [X] T008 [US2] Extend `guardedPostJson` in `src/qt/llm.cpp` / `include/midigenesis/qt/llm.h`: `onChunk`, `idleTimeoutMs`, `shouldCancel`, `idleTimedOut`, `stoppedByReader`; `transportFailure` maps idle to `provider.stream_idle` (FR-004, FR-008)
- [X] T009 [US2] Claude adapter streaming (`include/midigenesis/qt/claude.h`, `src/qt/claude.cpp`): `stream`, `streamIdleTimeoutMs` ("default 30000"), `onPartialText`, `cancelRequested`; body `stream: true`; accept header; result only from a complete accumulator (FR-003, FR-005)

## Phase 5: User Story 3 - No partial score commit (P1)

- [X] T010 [US3] `ProviderSettings::streaming` (`providers/claude/stream`, default false) in `providersettings.h/.cpp`; panel checkbox `providerStreaming` with accessible name, `setStreaming`, `setStreamIdleTimeoutMs` in `src/gui/panels.*` (FR-006)
- [X] T011 [US3] `MainWindow::composeWithProvider` passes the job cancel flag as `cancelRequested`; `planWithStructuredFallback` (`src/ai/structured.cpp`) returns the cancellation instead of falling back (FR-007)

## Phase 6: Polish

- [X] T012 Add an implemented MG-175 mitigation to T12 (runaway requests) in `docs/security/threat-register.json` citing `test_streaming_claude` / `test_streaming_studio` / `test_stream` slots; regenerate `docs/security/threat-model.md`; threat check clean
- [X] T013 Docs: streaming paragraph in `docs/security.md`
- [X] T014 Run `test_stream`, `test_streaming_claude`, `test_streaming_studio`, `test_claude_messages`, `test_llm_client`, `test_provider_panel`, `test_studio`, `test_structured*`, `test_tool_*` until green
- [X] T015 Commit `feat(mg-175): ...`; native gates (Debug, Release, core) on the clean tree; record evidence

## Dependencies

T001, T002 -> T003, T004, T005 -> T006 (red) -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 -> T013 -> T014 -> T015.

## Parallel example

T003, T004 and T005 are separate test files.

## Implementation Strategy

MVP = US1 (correct assembly). US2 adds safe stopping in the single transport; US3 proves the score is never touched by partial data.

## Phase 7: Convergence

- [X] T016 Add `test_streaming_claude::bytesAfterMessageStopAreIgnored` (events and garbage after `message_stop` on a held-open connection: the request completes successfully without waiting for the idle timeout) per Edge Cases / FR-004 (partial)
- [X] T017 Extend `test_streaming_studio::streamingSettingPersists` to reopen the studio on the same settings file and find streaming still enabled per FR-006 (partial)
