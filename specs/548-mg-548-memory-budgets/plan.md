# Implementation Plan: MG-548 Memory budgets

**Branch**: `548-mg-548-memory-budgets` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free `mg::MemoryBudget` (undo-history and rendered-audio caps, validation, settings conversion), a song-copy byte
estimate, and a byte cap on the legacy `UndoHistory` (oldest steps dropped, dropped count kept). The studio reads the
caps from settings, applies them to the document's legacy history and the transport's render cache, and shows plain
notices for dropped steps and renders too large to keep. `memory_budget_bench` measures song copies, the scene, the
workspace head, growth per stored version, legacy history growth with and without the cap, and rendered audio, with a
checker, negative fixtures and a recorded report.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX), Python 3 checker
**Primary Dependencies**: mg_core (score, project, pianoroll scene), mg_gui (StudioDocument), mg_qtsupport (render cache via TransportService), Windows `GetProcessMemoryInfo` in the bench only
**Storage**: temporary workspace directories in the bench
**Testing**: `core.memory_budget_standalone` (Qt-free), `test_memory_budget` (GUI: settings, notices, render-cache cap), `perf.memory_budget_checker`, `perf.memory_budget_smoke`, `perf.memory_budget_record`
**Constraints**: core Qt-free; static_assert constants
**Scale/Scope**: song160, notes100k, notes1m

## Constitution Check

| Principle | Status |
|---|---|
| II Core Qt-free | Pass (budget, estimate, history cap in mg_core) |
| V Test-first | Pass (red phase before implementation) |
| VI Honest | Pass (measured private bytes, load recorded, estimate vs measured factor reported) |
| Studio 2.0 durability | Pass (workspace history unchanged; caps only affect legacy in-memory undo and the audio cache) |

## Design

```cpp
// include/midigenesis/core/memory_budget.h
inline constexpr std::uint64_t kMiB = 1024ull * 1024ull;
inline constexpr std::uint64_t kDefaultUndoHistoryBytes = 512 * kMiB, kDefaultRenderCacheBytes = 256 * kMiB;
inline constexpr std::uint64_t kMinBudgetBytes = 16 * kMiB, kMaxBudgetBytes = 64ull * 1024 * kMiB;
struct MemoryBudget { std::uint64_t undoHistoryBytes = kDefaultUndoHistoryBytes, renderCacheBytes = kDefaultRenderCacheBytes; };
Status validateMemoryBudget(const MemoryBudget&);                 // memory.options
Result<MemoryBudget> memoryBudgetFromMegabytes(std::int64_t undoMb, std::int64_t renderMb);
std::uint64_t estimateBytes(const Composition&);                  // element storage
std::string describeHistoryLimit(std::size_t kept, std::size_t dropped, std::uint64_t cap);
```

`UndoHistory`: `setByteCap(bytes)` (0 = none, the old behaviour), `bytes()`, `droppedForMemory()`; each entry stores its
estimate; after push/cap change, while `bytes() > cap` and more than one entry: drop the oldest (cursor adjusted).

Studio: `StudioDocument::setMemoryBudget(MemoryBudget)` / `memoryBudget()` / `memoryNotice()` (empty when nothing was
dropped); `MainWindow` reads `memory/undoHistoryMb`, `memory/renderCacheMb`, applies them (render cache via
`transport_->renderCache()->setMaxBytes`), shows invalid-value and dropped-step notices in the status bar, and reports a
refused render (`RenderCacheStats::refused` increase) after playback load.

Bench `memory_budget_bench --out FILE [--cases a,b] [--versions N] [--edits N]` rows per case: `song_copy` (estimate,
measured delta of one copy), `scene` (measured delta of Scene::build), `workspace_versions` (private bytes after each of
N stored versions; slope over the second half), `legacy_history_uncapped` and `legacy_history_capped` (private bytes after
each of N edits; history bytes vs cap), `render_audio` (bytes per rendered minute of song160; cache stats with a cap
below one render). Schema `mg.memory.budget.v1`; checker validates structure, metadata, factor and slope fields.

## Project Structure

```text
include/midigenesis/core/memory_budget.h, src/core/memory_budget.cpp, include/midigenesis/core/project.h, src/core/project.cpp
src/gui/document.h/.cpp, src/gui/mainwindow.h/.cpp
tests/core_standalone/memory_budget_check.cpp, tests/gui/test_memory_budget.cpp
tests/tools/memory_budget_bench.cpp, scripts/memory_budget_check.py, tests/fixtures/perf/memory_budget_*.json,
tests/perf/memory_budget_smoke.cmake, tests/performance.cmake
docs/round3/research/memory-budgets.md, .autonomy/evidence/MG-548/
```

## Complexity Tracking

None.
