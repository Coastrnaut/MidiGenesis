# Implementation Plan: Region Lock panel and studio lock CLI agree (MG-2107)

**Branch**: `feat/g005-runner` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

Give `studio lock add --kind region` a `--scope section|track|chord|note|range` option (default range) so the CLI can add
every region lock the Region Lock panel adds, through the same `arrange::addRegionLock`; mark `lock add` and
`lock remove` as seam commands in the CLI-GUI parity map with the panel as their GUI route and Qt-free golden cases; and
add the acceptance Qt golden test that drives the panel offscreen and the CLI in memory through the same five adds and
five removes and compares the stored region locks after every step.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on Linux and macOS)

**Primary Dependencies**: mg_core arrange region locks (Qt-free), mg_studio_cli (studio command core), mg_gui
(RegionLockPanel, StudioDocument), Qt 6 Widgets and Test (test only)

**Storage**: the song workspace (in-memory store in tests)

**Testing**: `backlog.cap_0492c.ac01_region_lock_panel_cli_golden` (mg_studio_tests, offscreen); `governance.r6_cli_parity`
(map), `cli.r6_parity_golden` (new lock golden cases), the studio CLI suites (`^cli[.]` studio edit/lock tests)

**Target Platform**: Windows x64 of record; Linux and macOS dev builds

**Project Type**: desktop studio (Qt Widgets) plus its scriptable CLI

**Performance Goals**: the golden runs in under 30 s offscreen

**Constraints**: mg_core stays Qt-free; existing `--kind region` calls without `--scope` behave exactly as before; no
provider, no network; generated references regenerated with cmake/regen_generated.cmake, never hand-edited

**Scale/Scope**: studio_edit.cpp and studio_core.cpp (option and schema), parity map and checker (golden cases), one Qt
test, docs reference row, regenerated catalogue/report

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++/CMake/Qt Widgets only | Pass |
| II Local-first, offline, deterministic core | core untouched; no network | Pass |
| III Modular engines | both surfaces call the one core lock service | Pass |
| IV Verified MIDI correctness | locks only; no note changes | Pass |
| V Proportionate verification | golden over five scopes, both add and remove, plus refusals | Pass |
| VI Honest quality claims | not applicable | Pass |
| VII Provenance and privacy | the lock reason is stored as typed; no data leaves the machine | Pass |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/2107-mg-2107-experiment-runner-mg-evidence-system-measure-part-5/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/cli/studio/studio_edit.cpp           # --scope handling, schema, help text
src/cli/studio/studio_core.cpp           # pass --scope and --section to params (if not already)
tests/cli/studio/parity/parity-map.json  # lock add/remove -> seam
tests/cli/studio/parity/parity_check.cpp # golden cases lock add / lock remove
tests/gui/test_region_lock_cli_golden.cpp# acceptance Qt golden
tests/qt/CMakeLists.txt                  # link mg_studio_cli for it; backlog test name
docs/cli/README.md                       # lock add row
tests/resources/generated/...            # regenerated catalogue and parity report
```

## Complexity Tracking

None.
