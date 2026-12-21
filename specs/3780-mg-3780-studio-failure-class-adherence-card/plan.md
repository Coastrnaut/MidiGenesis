# Implementation Plan: Failure class with advice; adherence card (MG-3780)

**Branch**: `feat/g-studio-window-3` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free classifier maps a failure code to one of four fixed classes with a label and an advice sentence; the
window's compose job keeps the failed `Error` and, when the job fails, appends the class to the status line and posts
the same text as a notice. A Qt-free adherence card builder runs the same `analysis::briefAdherenceJson` the CLI
`adherence --prompt` prints and lists the unmet items; the Simple Compose page shows it in a label
`simpleAdherenceCard`, refreshed when the description or the song changes.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets (window, Simple page); mg_core helpers | **Testing**: `mg_studio_tests
test_failure_class_card` slots `failureClassAndAdvice` -> `backlog.cap_0247.ac02_failure_class_and_advice` and
`adherenceCardEqualsCli` -> `backlog.cap_0247.ac04_adherence_card_equals_cli` (runs the real `midigenesis adherence`
CLI on the saved song through `MG_CLI_EXE`); core checks in `tests/core_standalone/shell_simple_check.cpp`
**Constraints**: Qt-free helpers in src/shell; no resend, no network; the card never computes adherence values itself

## Constitution Check

- Qt-free core: classifier and card builder use mg_core only. PASS
- No silent resend / fallback: advice only, nothing is resent. PASS
- One source of truth: the card reads the CLI's function output. PASS

## Project Structure

```text
include/midigenesis/shell/generation_failure.h   # classes, classify, text
src/shell/generation_failure.cpp
include/midigenesis/shell/adherence_card.h       # AdherenceCard from a description and a song
src/shell/adherence_card.cpp
src/gui/mainwindow.h/.cpp                        # failure capture in startComposeJob, lastGenerationFailure()
src/gui/simple_compose_page.h/.cpp               # simpleAdherenceCard label
tests/core_standalone/shell_simple_check.cpp
tests/gui/test_failure_class_card.cpp
tests/qt/CMakeLists.txt                          # MG_CLI_EXE + dependency, two registrations
```

See [research.md](research.md), [data-model.md](data-model.md), [contracts/failure-and-card.md](contracts/failure-and-card.md),
[quickstart.md](quickstart.md). Post-design constitution check: PASS.
