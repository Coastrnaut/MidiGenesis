# Implementation Plan: MG-2798 Local Qwen entry state in the Models dock (extends MG-117)

**Branch**: `feat/r7-g007-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Residual of MG-117. The blocked-Qwen manifest row was removed on 2026-12-03 (02e3566725). This feature adds the named proof
`backlog.r8_525.ac01`: a Qt offscreen test that opens a standalone Models dock (`ModelManager`) on a temporary settings file and
an in-memory credential store, collects every shown text, and checks FR-001..FR-004; its oracle rejects two planted faults (the
MG-117 manifest table with a "blocked" Qwen row added back as a child table, and the local provider item disabled). Product code
changes only if a check fails (none expected).

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets and QtTest

**Primary Dependencies**: mg_gui (`ModelManager` in src/gui/panels.cpp), mg_core

**Storage**: a temporary QSettings ini file from QTemporaryDir; in-memory credential store (never the person's own store)

**Testing**: CTest `backlog.r8_525.ac01`, program `mg2798_models_dock_state` on mg_studio_tests, QT_QPA_PLATFORM=offscreen

**Target Platform**: Windows x64 of record; Linux/macOS dev builds

**Project Type**: desktop app (studio)

**Performance Goals**: N/A

**Constraints**: zero network objects and zero connections (the test never calls testConnection); no download

**Scale/Scope**: one test program (~150 lines), one CMake block in the group file

## Constitution Check

- II offline core and no outbound connections: the test counts network-access objects under the dock (must be 0) and never sends.
- III no automatic downloads: asserted by FR-004.
- V proportionate verification: one targeted test, two planted faults.
- VII privacy: in-memory credential store, temporary settings. Pass; re-check after design: pass.

## Project Structure

```text
specs/2798-.../ plan.md research.md data-model.md quickstart.md contracts/models-dock-texts.md tasks.md
tests/gui/mg2798_models_dock_state_test.cpp   # new
tests/privacy_provider_r7.cmake               # registers backlog.r8_525.ac01 inside the Qt guard
```

No src/ change planned (no new control, so no UX catalogue change).

## Complexity Tracking

None.
