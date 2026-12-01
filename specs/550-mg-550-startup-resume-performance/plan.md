# Implementation Plan: MG-550 Startup/resume performance

**Branch**: `550-mg-550-startup-resume-performance` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free open-phase model (`include/midigenesis/workspace/open_progress.h`: phases Lock, Database, Head, RecoveryScan,
Recovery, SessionStart, Services, Done; text, fraction, cancellable) and an optional observer on
`StudioDocument::attachWorkspace(dir, title, observer)`: `attachImpl` reports each phase before it starts; a cancel
request during a cancellable phase unwinds (the lock is released by the link's destructor; nothing was written) and
returns `doc.open.cancelled`. `MainWindow` opens with an observer that shows a `QProgressDialog` after 500 ms (phase text,
value, Cancel enabled only while cancellable). `startup_resume_bench` measures open, recovery open, .mgproj import, SMF
import and archive import per MG-543 case (p50/p95/max over 5 runs, phase timings for opens) with a checker, fixtures,
smoke and record.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX), Python 3 checker
**Primary Dependencies**: mg_core workspace (phase model, archive import MG-354), mg_gui (StudioDocument, MainWindow),
mg_workspace_qt (SQLite store, `sqliteStoreOpener`)
**Testing**: `core.workspace_open_progress` (Qt-free), `test_open_progress` (GUI: phase order, cancel at each cancellable
phase leaves the database bytes unchanged and the lock free, dialog behaviour), `perf.startup_resume_checker/smoke/record`
**Constraints**: no new workspace files; phases still run on the UI thread (measured); no speed target asserted

## Constitution Check

| Principle | Status |
|---|---|
| II Core Qt-free | Pass (phase model in mg_core) |
| V Test-first | Pass |
| VI Honest | Pass (measured p50/p95/max with load; no promised speeds; UI-thread phases reported) |
| Studio 2.0 durability | Pass (cancel before any write; recovery/session-start never cancelled half-way) |

## Design

- Phase order in `attachImpl`: Lock (tryAcquire) -> Database (store open, service open/create) -> Head (bridge attach,
  autosave, checkpoint scheduler) -> RecoveryScan (scanRecovery; decider) -> Recovery (recoverSession, only when needed)
  -> SessionStart (stage checkpoint) -> Services (journal, writer, backups) -> Done.
- Cancellation check: `if (observer && !observer(phase) && openPhaseCancellable(phase)) return doc.open.cancelled`.
- Read-only openers skip Recovery/SessionStart writes as today; phases are still reported.
- MainWindow: `QElapsedTimer`; observer creates the dialog lazily once 500 ms have passed, updates label/value,
  `setCancelButtonText` / disables Cancel for non-cancellable phases, `QCoreApplication::processEvents()`; on
  `doc.open.cancelled` the status bar says "Opening the song workspace was cancelled; nothing was changed."
- Bench rows: per case `open`, `open_after_unclean`, `import_mgproj`, `import_smf`, `import_archive` with runs (5) of ms,
  p50/p95/max (nearest rank), and for opens the median phase durations; metadata incl. load; schema
  `mg.startup.resume.v1`.

## Project Structure

```text
include/midigenesis/workspace/open_progress.h, src/workspace/open_progress.cpp
src/gui/document.h/.cpp, src/gui/mainwindow.cpp
tests/core_standalone/workspace_open_progress_check.cpp, tests/gui/test_open_progress.cpp
tests/tools/startup_resume_bench.cpp, scripts/startup_resume_check.py, tests/fixtures/perf/startup_resume_*.json,
tests/perf/startup_resume_smoke.cmake, tests/performance.cmake
docs/round3/research/startup-resume.md, .autonomy/evidence/MG-550/
```
