# Implementation Plan: Ask for N songs

**Branch**: `feat/mg-3660-factory-route` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)
**Pipelined**: specify..tasks now against MG-3656's contract (`specs/3656-mg-3656-factory-batch/contracts/factory.md` on
`feat/mg-3651-factory-batch`); implement only once MG-3656 is on proto/1217 (lead's instruction). The MG-3661 panel hook
is added when MG-3661 lands.

## Summary

A Qt-free parser reads a batch request (count, known kind, note) from the Create sentence. The simple page hands a batch
request to a new batch view instead of the single Create. The view builds the pool (MG-3653 `pool` in-process), plans
the run with a pilot of min(4, N) through MG-3656's runner library (`include/midigenesis/ai/factory.h`), shows the plan,
records the one approval (`consent.json`, decision 201), runs the pilot on a worker thread, lists outcomes, waits, and
runs the rest on Release. Automatic usage readings come from MG-3662 and are written to the run's `usage.json` before
each run step.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets in src/gui
**Primary Dependencies**: MG-3653 pool builder, MG-3656 runner library and run folder, MG-3655/MG-3588 routes,
MG-3660 page routing, MG-3662 reader
**Storage**: one run folder per request under `<studio data>/factory-runs/<time>-<kind>-<N>` (MG-3656 layout)
**Testing**: core check `factory_ask_check` (parser); offscreen GUI `test_factory_ask` with the fake claude (mock route
for the API half)
**Constraints**: nothing sent before Approve; pilot then explicit Release; one run at a time from the text box
**Scale/Scope**: N 1..1000; jobs per MG-3656/3668 (default 8)

## Constitution Check

- Consent and no silent fallback: the plan approval is the decision-201 approval; the runner enforces byte equality and
  the guard. PASS.
- Offline default: nothing contacts a provider before Approve. PASS.
- Qt-free core: parser in mg_core; runner is MG-3656's Qt-free library. PASS.
- Mocks never count as real models: tests use the fake claude only. PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/ai/factory_ask.h, src/ai/factory_ask.cpp   # parseBatchRequest, pilotSize, runFolderName
src/gui/factory_ask_view.h/.cpp                                  # plan view: plan, Approve, pilot, Release, list
src/gui/simple_compose_page.cpp, src/gui/studio_shell.cpp        # batch sentence -> the view (before MG-3660 routing)
tests/ai/factory_ask_check.cpp, tests/core/CMakeLists.txt
tests/gui/test_factory_ask.cpp
```

## Complexity Tracking

None.

## Shared paths (convergence T012)

- One planning path: `mg::ai::planAsk` (src/ai/factory_ask.cpp, Qt-free) builds the pool, the cells with the note and
  the MG-3656 plan; the view and `midigenesis factory ask` (src/cli/factory_batch_cli.cpp) both call it.
- One Claude Code route: MG-3656's CLI route moved from src/cli_ws/factory_host.cpp to src/qt/factory_cli_route.cpp
  (`mg::qt::makeFactoryCliRoute`), used by `midigenesis_ws factory` and the studio view.
- AiNewSongWindow::storeChartSong is the one new-song path (MG-3660's Apply and the view's Open).

