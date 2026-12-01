# Tasks: MG-519 Streaming preview

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/streaming-api.md, quickstart.md
**Tests**: required (test-first; red-phase log in `.autonomy/evidence/MG-519/`).

## Phase 1: Setup

- [X] T001 Register S543 (Microsoft Learn, Low Latency Audio) in docs/research/sources.json, docs/research/source-register.md and the MG-316 review inventory; note S480 reuse in docs/round3/research/mg-519-streaming-preview.md

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/unit/test_chunked_render.cpp: `renderRegion` equals slices of `render()` for melodic and drum fixtures, regions starting mid-note and at the end (FR-002, SC-002); `renderFrames` errors `audio.bad_rate`/`audio.too_long`
- [X] T003 [P] Write tests/core_standalone/streaming_check.cpp and register `core.streaming_standalone` (FR-007)
- [X] T004 Record the red-phase build in .autonomy/evidence/MG-519/red-phase-build.log
- [X] T005 Implement `renderFrames`, `renderRegion`, `kToEnd` and `render()` via the region path in include/midigenesis/export/audio.h, src/export/audio.cpp; existing audio tests are the regression oracle

## Phase 3: User Story 1 - no GUI block (P1)

- [X] T006 [US1] Test: concatenated stream equals whole render; with a throttled renderer (`beforeChunk` sleeps) `start()` returns before the render completes and the stream is not finished (SC-001, SC-002) in tests/unit/test_chunked_render.cpp
- [X] T007 [US1] Implement `ChunkStream` and `makeSongStream` in include/midigenesis/export/streaming.h, src/export/streaming.cpp: "chunksAhead >= 1; chunk >= 1 frame", bounded queue, non-blocking read
- [X] T008 [US1] PcmSource streaming mode and `PreviewPlayer::loadStreaming`; TransportService threshold (default 60 s), `isStreaming`, `streamStats`, describe text (include/midigenesis/qt/playback.h, src/qt/playback.cpp, include/midigenesis/qt/transport.h, src/qt/transport.cpp)
- [X] T009 [US1] Test in tests/qt/test_streaming_preview.cpp: a 90 s song streams; `claimAndLoad` returns without a whole render; logical reads equal the whole render; a short song is not streamed

## Phase 4: User Story 2 - cancellation (P1)

- [X] T010 [US2] Test: cancel during a throttled stream stops chunk production and joins within 2 s; reads after cancel are silence (SC-003, FR-004) in tests/unit/test_chunked_render.cpp
- [X] T011 [US2] Test: transport stop, seek, preemption by another owner, invalidation, release and destruction of the transport cancel and join the worker (analysis C1) (tests/qt/test_streaming_preview.cpp)

## Phase 5: User Story 3 - underrun reporting (P2)

- [X] T012 [US3] Test: reads faster than a throttled renderer count startup frames before the first chunk and underruns/underrun frames after it; the position stalls during an underrun; a render error ends the stream with the error code (FR-005, FR-006) in tests/unit/test_chunked_render.cpp

## Phase 6: User Story 4 - latency and memory (P2)

- [X] T013 [US4] Test: `firstChunkMs` >= 0 is reported (value printed to the log as a measurement on this host); peak buffered frames <= chunksAhead x chunk frames (SC-004, SC-005) in tests/unit/test_chunked_render.cpp
- [X] T014 [US4] MeterService refuses streamed audio with `meters.streaming` (src/qt/meters.cpp) and test it in tests/qt/test_streaming_preview.cpp

## Phase 7: Polish

- [X] T015 Release build -j 16; targeted ctest (chunked_render, streaming, transport, meter, render_cache, audio, export, studio, track_mixer) and full Release suite; core-only build and ctest; logs in .autonomy/evidence/MG-519/
- [X] T016 Write .autonomy/evidence/MG-519/README.md including the measured first-chunk latency values from the test log

**Optional real validation (owner)**: device output latency and audible dropouts with a real audio device.

## Dependencies

T002-T004 before T005; T005 before T006-T007; T007 before T008-T014.

## Phase 8: Convergence

- [X] T017 Add a streaming loop test in tests/qt/test_streaming_preview.cpp: with a loop of 1.0-2.0 s the playhead stays inside the loop after many reads and the stream restarts at the loop start per Spec Clarifications (loops) (partial)
