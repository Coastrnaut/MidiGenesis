# Implementation Plan: MG-518 Playback cache

**Branch**: worktree branch (spec dir `518-mg-518-playback-cache`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

- **Core** (mg_core, `include/midigenesis/export/render_cache.h`, `src/export/render_cache.cpp`):
  - `revisionHash(c)`: the SHA-256 of `toJson(c).dump()`, the canonical JSON.
  - `renderSettingsKey(opt, mix)`: sample rate, tail, gain, limiter, max seconds, respect-mute and `PreviewMix::key()`.
  - `instrumentId(backend)`: `kInstrumentSetId` for the oscillator, otherwise `backend->name()`. FluidSynth names include the version, file and SoundFont SHA-256 prefix.
  - `RenderRegion` and `RenderKey`, with scope, revision, instrument, region, settings and `text()`.
  - `RenderCache`: a byte-bounded LRU of `std::shared_ptr<const audio::Buffer>` with `find`, `insert` (refuses invalid keys, empty buffers and oversize buffers) and `getOrRender`. Invalidation goes through `invalidateScope(scope, keepRevision)`, `invalidatePrefix`, `invalidateInstrument` and `clear`. `setMaxBytes` and `stats` are also provided. A mutex guards all state (FR-008).
  - `measureTrackMeters` (MG-517) gains an optional `RenderCache*`. Stems use the scope `stem:<track id>`.
- **Qt support**:
  - `PreviewPlayer::loadBuffer(const audio::Buffer&)` loads a buffer without rendering. `load()` now uses it.
  - `TransportService` owns one `RenderCache` (`renderCache()`). `claimAndLoad` builds the key from the owner scope: `song`, `preview` or `candidate:<label>`. It reuses a hit with no render, and on a miss it renders, inserts and loads. `renderCount()` counts actual renders. The new `loadCount()` counts every load, hit or render, and `cacheHits()` counts hits.
  - `MeterService` uses the transport's cache for stems, and `loadCount()` replaces `renderCount()` as its generation.
- **GUI**:
  - MainWindow: a document change drops `song` and `stem:` entries, and an instrument backend change clears the cache.
  - ComposerWorkbench: `loadPlanText`, `generateProposals`, `reviseSelected` and `approveSelected` drop `candidate:` entries (FR-005).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX, Qt 6
**Storage**: memory only (FR-011)
**Testing**:
- `tests/unit/test_render_cache.cpp` (core): key coverage per change kind, LRU, byte bound, refusal, scope, prefix and instrument invalidation, render errors not cached, concurrent find/insert from 4 threads, and a randomized 1,000-operation bound check
- `tests/core_standalone/render_cache_check.cpp`
- `tests/qt/test_transport_cache.cpp`: a repeated claim after another owner is a hit that is sample-identical with no render; an edit (different content) misses; a different backend name misses; meter stems hit on the second measure
- GUI: existing `test_studio` and `test_track_mixer` expectations (an edit re-renders), plus a workbench test that proposals invalidate `candidate:` entries

**Constraints**: Qt-free core. No change to the rendered samples. Existing transport semantics stay the same (same key and fresh means no reload).

## Constitution Check

- Qt-free core: the cache is std-only. Pass.
- No second master (the workspace principle): the cache holds derived audio keyed by content, not an authority. Pass.
- Honest evidence: hit and miss counts are observable, and nothing is claimed about device playback. Pass.

## Thread boundaries

The cache is shared between the GUI thread and the MG-519 worker. Every public method takes the mutex, and buffers are immutable `shared_ptr<const Buffer>`, so a reader never observes mutation.

## Project Structure

```text
include/midigenesis/export/render_cache.h, src/export/render_cache.cpp (new)
include/midigenesis/export/meters.h, src/export/meters.cpp (optional cache)
include/midigenesis/qt/playback.h, src/qt/playback.cpp (loadBuffer)
include/midigenesis/qt/transport.h, src/qt/transport.cpp (cache, counters)
src/qt/meters.cpp; src/gui/mainwindow.cpp; src/gui/composer_workbench.cpp
tests/unit/test_render_cache.cpp, tests/core_standalone/render_cache_check.cpp, tests/qt/test_transport_cache.cpp, tests/gui/test_composer_workbench.cpp
docs/round3/research/mg-518-playback-cache.md (S541 Ableton freeze, S542 QCache)
```
