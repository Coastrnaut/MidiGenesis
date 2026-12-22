# Implementation Plan: The studio screen says why the oscillator plays (MG-2300)

**Branch**: `feat/r7-g006-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2300-mg-2300-extends-mg-062-local-llm-connection/spec.md`

## Summary

The studio window's Play status names the sound source in brackets. On a fallback from FluidSynth to the original
oscillator it will add "; FluidSynth cannot be used: <cause>". The text is built by one small free function in the GUI
layer (`playStatusText`) so the window and the test use the same wording; the window's play path calls it instead of
building the bracket inline. One offscreen GUI test, `backlog.r8_027.ac01`, drives Transport > Play with an unloadable
library path and with default settings, and runs its check once on a planted renderer-name-only status that must fail.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: Qt 6 Widgets (mg_gui); the existing `qt::BackendResolution` (fellBack, cause)

**Storage**: N/A (no settings or song change)

**Testing**: CTest + QtTest runner `mg_studio_tests` (offscreen)

**Target Platform**: Windows x64 of record; Linux and macOS dev platforms

**Project Type**: desktop application (studio GUI)

**Performance Goals**: N/A (one string per Play)

**Constraints**: no network, no provider, no audio or MIDI change, goldens unchanged; mg_core untouched (Qt-free rule)

**Scale/Scope**: about 30 lines of product code, one test program

## Constitution Check

- I Native toolchains: built with the existing presets; no new dependency. PASS
- II Local-first, offline, deterministic core: mg_core untouched; no network. PASS
- III Modular engines, safe optional integrations: FluidSynth stays optional and user-installed; the fallback is announced
  on the main screen (strengthens "no silent fallback"). PASS
- IV Verified MIDI correctness: no MIDI change. PASS
- V Proportionate verification: one targeted test with a planted fault run every time. PASS
- VI Honest claims: the status names only what plays and the recorded cause. PASS
- VII Provenance, privacy, license: the cause text may contain a local path chosen by the person; it stays on screen,
  nothing is logged or sent. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2300-mg-2300-extends-mg-062-local-llm-connection/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/play-status.md
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/play_status.h            # new: playStatusText(describe, resolution)
src/gui/play_status.cpp          # new
src/gui/mainwindow.cpp           # play path calls playStatusText (one line)
src/gui/CMakeLists.txt           # adds play_status.cpp to mg_gui (or the source list it uses)
tests/gui/mg2300_play_fallback_reason_test.cpp   # new test program
tests/gui/privacy_provider_r7.cmake              # new: registers backlog.r8_027.ac01 (group R7-G006 GUI tests)
tests/CMakeLists.txt             # one include line
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # row if the core filter drops the test
```

**Structure Decision**: a free function beside the window keeps the wording in one place and testable; the test lives
in its own program file so it does not touch `window_user_flows_test.cpp` (another slot's area).

## Complexity Tracking

None.
