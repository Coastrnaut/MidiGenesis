# Implementation Plan: Factory status shows a live send as sending (live) (MG-3772)

**Branch**: `feat/g-factory-followups` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

The per-cell state reader (`cellStates`) gains a "runner is live" input, false by default so every runner decision stays
the same (FR-006). With it true, a latest attempt still `sending` without a recovery record reads state `sending`, class
`live`, next action "the live runner is sending this cell; wait for its outcome (do not rerun)". `runStatus`,
`watchOnce` and `attention` work out liveness with the existing `runnerAlive` (MG-3669 rule) at the reader's time and
pass it on. `runStatus` adds `runner_live`. The runner's own status table (`writeStatusTsv`) is written with
live true while the runner holds the lock. The CLI text prints `sending (live)`. `factory rerun` on a live run is already
refused by `takeRunnerLock` (`factory.runner_busy`, before any send); a test pins that (FR-005).

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_ai factory runner (Qt-free), the midigenesis/midigenesis_ws CLI
**Storage**: the run folder (runner.lock, cells/NNN/attempt-K/record.json, recovery.json, status.tsv)
**Testing**: `core.factory_run` (planted lock with the Liveness seam, planted subscription route) and
`cli.factory_status_live` (a CMake script test: planted folder, lock on another host with a fresh heartbeat)
**Target Platform**: Windows x64; Linux and macOS development builds
**Project Type**: CLI + library
**Performance Goals**: one extra small file read per status call
**Constraints**: Qt-free core; runner decisions unchanged; nothing sent in tests
**Scale/Scope**: factory_run.cpp, factory_watch.cpp, factory.h, factory_batch_cli.cpp, two tests, docs/cli README

## Constitution Check

- **II. Offline, Qt-free core**: no new dependency. Pass.
- **III. Safe optional integrations**: removes a misleading rerun advice that could cause a double send; no resend. Pass.
- **V. Proportionate verification**: planted folders only. Pass.
- **VI. Honest claims**: a live send is shown as in progress, not as interrupted. Pass.

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/ai/factory.h       # cellStates(runDir, runnerLive=false); runStatus(runDir, now=0, live={}); writeStatusTsv(runDir, runnerLive=false)
src/ai/factory/factory_run.cpp         # cellStates live branch; runStatus runner_live; runner passes live=true to writeStatusTsv
src/ai/factory/factory_watch.cpp       # watchOnce/attention liveness; in-flight counts sending (live)
src/cli/factory_batch_cli.cpp          # text "sending (live)"
tests/core_standalone/factory_run_check.cpp
tests/cli/factory_status_live.cmake + tests/cli/CMakeLists.txt
docs/cli/README.md
```

**Structure Decision**: extend the existing state reader with one input; no new file in src.
