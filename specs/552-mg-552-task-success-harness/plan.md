# Implementation Plan: MG-552 Task success harness

**Branch**: `worktree-agent-ad2e94b6b074f298b` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

`task_success_harness` (tests/tools/task_harness, Qt Widgets, links mg_gui) opens the real `MainWindow` in the
Studio 2.0 shell (`Options::shell = "studio2"`) on a fresh song workspace folder (`Options::workspaceDir`, real SQLite
through `StudioDocument::attachWorkspace`) per journey run, delivers synthetic input with QTest (S432) to the actual
controls, answers modal dialogs from a 5 ms poll inside their own event loop (MG-314 pattern), and ends every journey
with an oracle over the document's committed revision, history and song. The JSON report `mg.task.success.v1`
carries per-step counts and outcomes, per-journey completion rate, step error rate, expected refusals, gaps and timing
(median, min, max) with host load. `scripts/task_success_check.py` validates reports (with negative fixtures). Every
report says "scripted automation of the UI; not a usability result".

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX), Python 3.10+
**Primary Dependencies**: mg_gui (MainWindow, StudioShell, SimpleComposePage, LayeredRollWidget, SectionEditPanel,
ComposerWorkbench), Qt6::Widgets, Qt6::Test, mg_core (composeSong for preconditions)
**Storage**: real song workspace folder with workspace.sqlite in a QTemporaryDir per run
**Testing**: `usability.task_success_checker` (fixtures), `usability.task_success_smoke` (one counts-only run of all
journeys offscreen + checker), `usability.task_success_record` (checker on the recorded report)
**Target Platform**: Windows x64, Release, offscreen platform only
**Performance Goals**: none asserted; timing is reported, never gated
**Constraints**: GUI thread; no network object; no provider; empty credential store; no audio device
**Scale/Scope**: 6 base journeys x 3 runs for the record; later features add journeys

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: MSVC/CMake/Qt test tool |
| II Core Qt-free | Pass: tool only; mg_core untouched |
| III Offline, no hidden fallback | Pass: empty credential store, no provider configured, network objects fail the run |
| V Test-first | Pass: checker and negative fixtures plus a red-phase run before journeys exist |
| VI Honest | Pass: scripted label on every report; gaps recorded, never faked; timing with host load |
| Studio 2.0 durability | Pass: every edit goes through the shell, document and workspace commit path; oracles read committed state |
| VII Provenance | Pass: S930..S931 registered; S430/S431/S432 reused |

Post-design re-check: unchanged (no core change, no schema change, no migration).

## Design

### Harness framework (`tests/tools/task_harness/harness.{h,cpp}`)

- `Harness` owns the temporary root, the current `MainWindow`, the modal poll, the dialog handler queue and the step
  recorder. API used by journeys:
  - `openStudio(folder)` / `closeStudio()` (normal close path),
  - `step(id, method, primary)` starts a step record; `click`, `chord`, `type`, `clickTab`, `menu(actionName)`
    (click the menu-bar title, then the item), `expectDialog(handler)`; every input increments counts,
  - `waitFor(pred, ms, what)` (not an interaction; timeout -> step error),
  - `ok(detail)`, `error(detail)`, `refusedExpected(detail)`, `gap(missing, owner)` close the step,
  - `oracle(name, bool, detail)` adds oracle evidence; any false -> run `failed`.
- `Journey { id, title, goal, feature, setup, run }`; `journeyRegistry()` collects the base journeys
  (journeys_base.cpp) and later features' files.
- Timing: `std::chrono::steady_clock` from the first `step()` to the end of the run function (oracles included);
  setup untimed.
- Host: processor name (registry), logical CPUs, busy fraction over 1 s (`GetSystemTimes`), Qt version, build config,
  source revision passed by `--revision`.
- Concurrency guard: Toolhelp snapshot; refuse (exit 4) a timed run when another process named studio_baseline,
  frame_budget_bench, interaction_latency_bench, workspace_scale_bench, roll_render_bench or task_success_harness runs
  (own pid excluded). `--counts-only` reports null timing and skips the guard.
- Run timeout: `--timeout-s` (default 900) arms a timer that exits 5 without writing a report.

### Base journeys (`tests/tools/task_harness/journeys_base.cpp`)

| Id | Setup (untimed) | Timed steps (shell) | Oracle |
|---|---|---|---|
| first_song | fresh workspace | click prompt, type description, click Create, wait, click Listen | notes > 0, committed token == shown token, history >= 1, no pending edit |
| edit | song committed | Ctrl+2, click roll, Ctrl+Right, Ctrl+Space, Up | one new version after debounce; only active track differs; one pitch +1 |
| arrangement | song with sections | Ctrl+3, View > Section inspector, choose "Duplicate after itself", Preview, Commit | one new version; section count +1 |
| compare | song + plan (workbench loadPlanText) | View > Composer workbench, Proposals tab, Generate, select first, Compare, Approve | compare text non-empty; one new version; gap: candidate comparison panels (MG-511) |
| restore | song + 2 edits (3 versions) | probe: Edit > Restore version, Cancel (refused_expected, nothing changes); Edit > Restore version, choose oldest, OK, Yes | head song == chosen version's song; history +1; earlier versions still present |
| resume | song + edit committed | Ctrl+Q (close), open the same song workspace | same committed token and song; no network object |

### Report and checker

See [contracts/task-success-report.md](contracts/task-success-report.md) and [data-model.md](data-model.md).
CLI: `task_success_harness --plan PLAN.mgl --out FILE [--runs N(1..20)] [--journeys a,b] [--counts-only]
[--timeout-s S] [--revision SHA]`; exits 0 ok, 1 journey failed / unstable counts / network object, 2 usage or not
offscreen, 3 FILE exists, 4 other benchmark running, 5 timeout.

## Project Structure

```text
tests/tools/task_harness/harness.h, harness.cpp, journeys_base.cpp, main.cpp
scripts/task_success_check.py
tests/fixtures/usability/task_success_*.json
tests/usability.cmake (included from tests/CMakeLists.txt next to round3_ux.cmake)
docs/round3/research/task-success-harness.md
docs/round3/evaluation/task-success.md (journey report, scripted label, gaps)
.autonomy/evidence/MG-552/
```

## Complexity Tracking

None.
