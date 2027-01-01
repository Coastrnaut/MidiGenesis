# Implementation Plan: The Compose box names the AI that is asked

**Branch**: `feat/mg-1318-compose-box-name` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

The Compose window gets its box's name from the place that already decides which AI is asked. Claude chosen: "Plan with Claude".
Everything else: today's words.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (src/gui only)

**Primary Dependencies**: none new

**Storage**: none

**Testing**: Qt Test offscreen, tests/gui/test_provider_entrypoints.cpp (mock model adapters, no network)

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Constraints**: no change of the request, the consent question, the limits or the tooltip (FR-005)

**Scale/Scope**: 3 source files, 1 test file, 1 test list

## Where the change goes (read at af4c1e41fc; decisions in [research.md](research.md))

- `src/gui/panels.{h,cpp}`: `CompositionWizard::setPlannerName(name)` sets the box's text and its spoken name together (FR-003).
- `src/gui/mainwindow.cpp`, `configureWizard`: its Claude branch calls it before the gate is read, so a switched-off box is named
  too (FR-001). The other branch doesn't call it (FR-002). `composeFromWizard` picks the way by the same setting (FR-004).

No data model and no contracts: nothing is stored and no public interface changes.

## Constitution Check

- II Offline core: mg_core isn't touched. Pass.
- III No silent switch: the choice of the provider is unchanged; its name is shown. Pass.
- V Proportionate verification: one test with four states and one plant for each acceptance point. Pass.
- VI Honest claims: a false name goes; no new claim about consent, cost or model. Pass.
- VII Privacy: consent and what is sent are unchanged. Pass.

After the design: unchanged.

## Project Structure

```text
src/gui/panels.h, src/gui/panels.cpp       # the box
src/gui/mainwindow.cpp                     # configureWizard
tests/gui/test_provider_entrypoints.cpp    # composeBoxNamesTheAi
tests/qt/CMakeLists.txt                    # test name
```

## Complexity Tracking

None.
