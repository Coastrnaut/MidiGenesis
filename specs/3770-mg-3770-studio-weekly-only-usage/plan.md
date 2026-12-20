# Implementation Plan: Studio weekly-only usage (MG-3770)

**Branch**: `feat/g-factory-followups` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

`writeUsage` (mg_ai factory runner) gains a `fiveHourReported` argument, default true. With true it writes exactly the
fields it writes today (AC-2). With false it writes five_hour_percent null and five_hour_reported false (AC-1). The
studio factory view passes the reading's `fiveHourReported`. The runner's typed-reading loader reads
five_hour_reported false as a weekly-only reading (five-hour 0, not reported), so the MG-3769 guard applies only the
weekly stop. A null five-hour figure without the flag still reads as -1 and stays invalid (AC-3).

## Technical Context

**Language/Version**: C++20 (MSVC; GCC/Clang/Apple Clang development builds)
**Primary Dependencies**: mg_ai factory runner, Qt Widgets (the view only); no new dependency
**Storage**: the run folder's usage.json
**Testing**: `core.factory_run` (mg_core_tests factory_run_check) and `test_factory_ask` (Qt offscreen, fake Claude Code)
**Target Platform**: Windows x64 (runs of record), Linux and macOS development builds
**Project Type**: desktop studio + CLI runner
**Performance Goals**: n/a (one small file write per reading)
**Constraints**: Qt-free core unchanged; byte-identical output for readings with a five-hour figure; no provider call in tests
**Scale/Scope**: three source files, two tests

## Constitution Check

- **I. Native toolchains**: C++ only. Pass.
- **II. Offline, Qt-free core**: mg_ai change is Qt-free; the view stays in src/gui. Pass.
- **III. Safe optional integrations**: the usage guard is unchanged (weekly 79% stop; five-hour pause where reported). Pass.
- **V. Proportionate verification**: planted readings and the fake program only. Pass.
- **VI. Honest claims**: a figure that was not reported is no longer recorded as 0%. Pass.

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/ai/factory.h       # writeUsage(..., bool fiveHourReported = true)
src/ai/factory/factory_run.cpp         # writeUsage body; typedInReading reads five_hour_reported false
src/gui/factory_ask_view.cpp           # passes r->fiveHourReported
tests/core_standalone/factory_run_check.cpp
tests/gui/test_factory_ask.cpp
```

**Structure Decision**: extend the one writer and the one reader of usage.json; no new file.
