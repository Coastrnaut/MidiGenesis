# Implementation Plan: MG-3635 · MGChart Qt monitoring and revision review (F26)

**Branch**: `speckit/f-surfaces` (code on main: 3970674a3, 0841a195b, d43323adb, 93e975cb2, a8562c6cd, bc2ce6fe2) |
**Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

Built and gated (20261217T051341Z): a Qt Widgets panel (`ExperimentMonitorPanel`) over a Qt-free read model
(`mg::monitor::MonitorSource`, `FolderMonitorSource`) that the CLI shares (MG-3634). Reads run through QtConcurrent and
QFutureWatcher with per-request generations, so late answers are dropped. `midigenesis_studio --monitor DIR` opens it.
This plan adds the one gap from the ledger note: `FolderMonitorSource::listRuns` and `runFolder` also recognise
lifecycle controller workspaces (`run.json`, MG-3629), with a derived run id, and `rowOf` reads their run record.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets and Concurrent for the panel only
**Primary Dependencies**: mg_core (read model in src/workspace, Json, SHA-256, experiment controller status/cancel)
**Storage**: the experiment folder: run workspaces, `revisions/*.json`, `pointers/<title>.json` and `.journal`
**Testing**: Qt Test offscreen `test_experiment_monitor` (tests/gui/test_experiment_monitor.cpp, registered in
tests/qt/CMakeLists.txt, 180 s timeout, RESOURCE_LOCK qt-offscreen)
**Target Platform**: Windows x64 of record; Linux and macOS development platforms
**Project Type**: desktop app panel + Qt-free library
**Performance Goals**: refresh returns in under 200 ms during a 1.5 s read; 5 s auto refresh
**Constraints**: core Qt-free; two writes only, each confirmed; record size caps (64 MiB records, 1 MiB identity)
**Scale/Scope**: one experiment folder; tens to hundreds of runs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: Qt Widgets, no web or Python GUI |
| II Offline, Qt-free core | Pass: read model in src/workspace uses std::filesystem and mg::Json only; the panel is in src/gui |
| III Modular, safe | Pass: no network; the folder is named by the person at start-up; record paths confined to the folder |
| IV Verified MIDI | n/a (no MIDI written) |
| V Proportionate verification | Pass: one offscreen test plus a new case for controller workspaces |
| VI Honest | Pass: missing values read "unknown"; stale rows marked, never shown as current |
| VII Privacy | Pass: synthetic fixtures in a temporary folder |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/3635-mg-3635-mgchart-qt-monitoring-revision-review/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/monitor.md
└── checklists/
```

### Source Code

```text
include/midigenesis/workspace/experiment_monitor.h   MonitorSource, FolderMonitorSource, rows, nodes, runState, lineDiff
src/workspace/experiment_monitor.cpp                 read model; gap: controller workspaces in listRuns/runFolder/rowOf
src/gui/experiment_monitor_panel.h/.cpp              the panel (queue, details tabs, controls, keyboard, worker reads)
src/gui/main.cpp                                     --monitor DIR
docs/guides/quickstart.md                            one line on --monitor
tests/gui/test_experiment_monitor.cpp                offscreen test (gap: a controller workspace case)
tests/qt/CMakeLists.txt                              test registration
```

**Structure Decision**: the read model moved from src/gui to src/workspace (a8562c6cd) so the CLI shares it; the panel
stays in src/gui.

## Complexity Tracking

None.
