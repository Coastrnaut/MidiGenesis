# Implementation Plan: Stop, Pause and Resume in the factory windows are certain

**Branch**: `feat/mg-4852-4850-factory-window` (MG-4852) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4852-mg-4852-factory-stop-certain/spec.md`; research sweep X, finding X-2 (read, not
reproduced), at 143b9de2cf.

## Summary

The runner gets an optional request object that a window shares with it. Stop and Pause are set there first and in the run folder
second. The runner looks at both at the start of its checks and once more directly before it records an attempt (the Claude Code route looks at Stop a last time right before the program starts), so a request that
comes during the usage reading still counts. Removing a mark reports a failure. Both windows use one small helper for asking,
clearing and the words, and their end sets the request before it waits.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for Linux and macOS CI)

**Primary Dependencies**: mg_core (`src/ai/factory`, Qt-free); Qt 6 Widgets for `src/gui`

**Storage**: the existing STOP and PAUSE files of a run folder; no new file and no new field

**Testing**: CTest, Qt offscreen, `tests/gui/test_mg4852_stop_is_certain.cpp` (registered by the gui test glob); a blocking mock route in
the test, never the real Claude Code. Regression: `test_factory_ask`, `test_factory_panel`, `core.factory_run*`, `cli.factory_*`

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: desktop studio plus Qt-free core library

**Performance Goals**: no measurable change; two flag reads and two file looks more per song

**Constraints**: mg_core stays Qt-free; nothing is resent; a run without the request object behaves byte for byte as before

**Scale/Scope**: 2 core files, 5 GUI files (one pair new), 1 new test file

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ only; no platform switch in the source | pass |
| II Local-first, offline core | no network; the core gets two atomic flags | pass |
| III Safe optional integrations | fewer sends only; no fallback, no switch, no resend (FR-010) | pass |
| V Proportionate verification | one test per acceptance point, each with a plant that turns it red | pass |
| VII Provenance and privacy | no new stored text; plan, consent and song records unchanged | pass |
| Studio 2.0 | the person's Stop holds although the disk refuses the mark | pass |

Post-design re-check: unchanged, pass.

## Design by FR

- **FR-001, FR-011, FR-012**: `RunControl {stop, pause}` in `include/midigenesis/ai/factory.h`; `RunOptions::control`. The runner's
  look order is: STOP file, stop request, PAUSE file, pause request.
- **FR-002**: the same look runs again under the start lock after the gate has said "go", before the attempt number is taken. A
  stored usage hold found by that gate is dropped with it.
- **FR-003, FR-004, FR-005**: `setFlag` names the mark's full path and the reason for a failed write or removal
  (`factory.mark_not_written`, `factory.mark_not_removed`). `src/gui/factory_run_hold.{h,cpp}` asks, clears and makes the sentence.
- **FR-006**: both destructors ask through the helper before they wait.
- **FR-007**: the look keeps today's rule for a presence that can't be examined.
- **FR-008**: the Run page keeps the folder of the run it started.
- **FR-009**: the batch window's state is `running` while a step runs.

## Project Structure

### Documentation (this feature)

```text
specs/4852-mg-4852-factory-stop-certain/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/stop-pause.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/factory.h
src/ai/factory/factory_run.cpp
src/gui/factory_run_hold.h, factory_run_hold.cpp   (new)
src/gui/factory_ask_view.h, factory_ask_view.cpp
src/gui/factory_run_page.h, factory_run_page.cpp
tests/gui/test_mg4852_stop_is_certain.cpp          (new)
```

**Structure Decision**: the rule lives in the one runner; the windows share one helper, so the two can't drift apart.

## Neighbours

- MG-4720 changes `factory_run_page.cpp` (`options()`, `launch()`), `RunOptions` and the runner's plan part. No shared function body
  except `launch()`; both sides only add lines.
- MG-4850, User Story 4 (the batch window's question, the status bar) changes the same window files and joins together with this feature.
- MG-4566 adds Release to the Run page (`factory_run_page.cpp`): keep both sides.
- MG-4864 owns the question boxes, except the closing questions (MG-4850).
- MG-4833 changes `spendSoFar`, `sessionLimitUntil`, `writeConsent` and `releaseRun`, not the gate.
