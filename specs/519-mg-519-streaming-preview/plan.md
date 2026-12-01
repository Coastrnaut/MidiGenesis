# Implementation Plan: MG-519 Streaming preview

**Branch**: worktree branch (spec dir `519-mg-519-streaming-preview`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

- **Core: region rendering** (`include/midigenesis/export/audio.h`, `src/export/audio.cpp`)
  - `audio::renderFrames(c, opt)` returns the total frame count, or `audio.bad_rate` / `audio.too_long`.
  - `audio::renderRegion(c, opt, first, count)` returns frames [first, first+count) of the whole render, sample-identical to them. Every note's samples depend only on the absolute sample index. Tracks and notes are summed in the same order. The drum noise generator is advanced over the samples before the region. The limiter is per sample.
  - `render()` becomes `renderRegion(c, opt, 0, kToEnd)`. Existing outputs stay identical: all MG-097/MG-100 hashes and tests are kept.
- **Core: streaming** (`include/midigenesis/export/streaming.h`, `src/export/streaming.cpp`)
  - `ChunkStream` holds a std::thread worker, a bounded deque of chunks (at most `chunksAhead` queued; the worker waits on a condition variable) and a non-blocking `read()`.
    - When audio is missing, `read()` writes silence and does not advance the position. Silence before the first chunk counts as startup frames; silence after it counts as underruns and underrun frames.
    - `cancel()` stops and joins the worker. `start(from)` restarts at a frame.
  - Stats: first-chunk latency on `steady_clock`, chunks rendered, peak buffered frames, frames read, finished, cancelled and error.
  - `beforeChunk` is a test hook (throttling).
  - `makeSongStream(c, opt, so)` streams the oscillator using a copy of the composition.
- **Qt support**
  - `PcmSource` gets a streaming mode: `setStream(shared_ptr<ChunkStream>)`.
    - `readData` pulls floats, converts them to 16-bit and follows the stream position.
    - `setPlaying(true)` starts the worker when it is not running. `seekFrame` restarts it while playing and otherwise cancels it.
    - The loop end restarts the stream at the loop start. `setPcm` drops the stream (cancel and join).
    - `streaming()` and `stream()` accessors.
  - `PreviewPlayer::loadStreaming(c, opt, so)` sets up a stream without rendering.
  - `TransportService`:
    - `setStreamingThreshold(seconds)`, default 60; 0 disables streaming. `claimAndLoad` streams when the backend is the oscillator and the song is longer than the threshold. It does not use the cache for streams, and it still counts a render and a load.
    - `isStreaming()` and `streamStats()`. `describe()` appends ", streaming: N underruns" when streaming.
  - `MeterService::measure` refuses streamed audio with `meters.streaming` (the full played PCM does not exist), so the meters show "Not measured" instead of guessing.
- **GUI**: no new widgets. The status bar message after Play uses `describe()`, which reports streaming and underruns.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX, Qt 6
**Threading**: one worker thread per stream. The audio pull (Qt audio thread with a device, or the caller in logical mode) only takes a short mutex for chunk bookkeeping and never waits for a render. The GUI thread only starts and cancels streams.
**Testing**:
- `tests/unit/test_chunked_render.cpp`:
  - `renderRegion` equals the slices of `render()` (including drums and region starts in the middle of a note), and the concatenated stream equals the whole render.
  - With a throttled renderer, the start call returns before the render completes.
  - Cancel stops chunk production and joins within 2 s.
  - Underruns are counted under a throttled renderer with fast reads, and the position stalls during an underrun.
  - Peak buffered frames are at most (chunksAhead + 1) x chunk.
  - First-chunk latency is reported.
  - An error ends the stream.
- `tests/core_standalone/streaming_check.cpp`.
- `tests/qt/test_streaming_preview.cpp`:
  - A 90 s song is streamed by the transport.
  - `claimAndLoad` returns before the worker has rendered the whole song.
  - Playback reads equal the whole render.
  - stop/seek/new owner/release cancel the worker, and a stream with no device reports logical mode only.
  - The meters refuse a stream.
  - A short song is not streamed.

**Constraints**: the bytes of whole renders stay unchanged. Streams are not persisted, and they never touch the network.

## Constitution Check

The core stays Qt-free (std::thread only). No behaviour changes for songs shorter than 60 s. Underruns and latency are measured and reported honestly; device latency is not claimed. Pass.

## Project Structure

```text
include/midigenesis/export/audio.h, src/export/audio.cpp (renderFrames, renderRegion, kToEnd)
include/midigenesis/export/streaming.h, src/export/streaming.cpp (new)
include/midigenesis/qt/playback.h, src/qt/playback.cpp; include/midigenesis/qt/transport.h, src/qt/transport.cpp; src/qt/meters.cpp
tests/unit/test_chunked_render.cpp, tests/core_standalone/streaming_check.cpp, tests/qt/test_streaming_preview.cpp
docs/round3/research/mg-519-streaming-preview.md (S543, S480)
```
