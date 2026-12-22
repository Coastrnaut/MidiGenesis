# Implementation Plan: Window user flows (MG-3840)

**Branch**: `feat/g-flows-splits` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Two new test programs and one CMake include, no product change:

- `tests/gui/window_user_flows_test.cpp` (runner `mg_studio_tests`, CTest `gui.window_user_flows`): four test
  functions, one per row (W7-43, W7-47, W7-54, W7-67). Each builds a classic `MainWindow` with temporary paths, runs
  its flow check as shipped (must return no failure) and with its plant (must return the named failing step).
- `tests/gui/studio_missing_runtime_test.cpp` (runner `mg_qt_tests`, CTest `gui.studio_missing_runtime`, Windows only):
  starts the real `midigenesis_studio --smoke-test` through `QProcess` three ways (Qt folder removed from `PATH`;
  a copied program folder whose `qt.conf` points at an empty plugin folder; the complete program) with
  `QT_FORCE_STDERR_LOGGING=1`, a 30 s bound and kill of its own child only; and reads the troubleshooting section.
- `tests/gui/window_user_flows.cmake`, included once from `tests/CMakeLists.txt` (a one-line shared change).
- Table rows: W7-43/47/54/67/118 covered; W7-01 and W7-117 open with the scope-finding reasons; S-19 covered.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: Qt 6 Widgets/Test, mg_gui, mg_core, mg_workspace_qt (through mg_gui)
**Storage**: temporary folders (settings ini, journal, library, song workspace)
**Testing**: CTest offscreen, TIMEOUT 300 (flows) and 180 (missing runtime); docs.user_flows, docs.failure_paths
**Target Platform**: Windows of record; gui.window_user_flows on every Qt platform; gui.studio_missing_runtime Windows only
**Constraints**: offline; no real settings store (the classic window takes `settingsFile`); the missing-runtime test
runs the real program only with `--smoke-test`, which never writes settings or prompts
**Scale/Scope**: 2 test sources, 1 cmake file, 2 TSV files

## Constitution Check

- I Native toolchains: C++/CMake/Qt only. PASS
- II Offline: no provider, no network object; the preview fallback test plays with `audioDevice=false`. PASS
- III Safe integrations: the FluidSynth fallback is exercised as shipped (announced, never silent). PASS
- V Proportionate verification: every flow has an in-test planted run; failures are judged by exit code. PASS
- VI Honest claims: W7-01 and W7-117 stay open with measured reasons; no claim of a render. PASS
- Qt-free core: untouched; tests in Qt runners only. PASS

Post-design re-check: PASS.

## Project Structure

```text
tests/gui/window_user_flows_test.cpp      # new
tests/gui/studio_missing_runtime_test.cpp # new (Windows)
tests/gui/window_user_flows.cmake         # new, registers both
tests/CMakeLists.txt                      # + include line
tests/docs/user_flows/user-flows.tsv      # rows
tests/docs/failure_paths/failure-paths.tsv # S-19
```

## Complexity Tracking

None.
