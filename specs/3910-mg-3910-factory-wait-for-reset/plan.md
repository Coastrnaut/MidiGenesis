# Implementation Plan: Factory --wait-for-reset (MG-3910)

**Branch**: `feat/factory-reset-and-config-dir` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3910-mg-3910-factory-wait-for-reset/spec.md`

## Summary

The factory runner gets one opt-in loop around its existing worker round: when a round ends because a usage limit was
reached, the runner keeps its lock, writes a paused status with a `waiting` part, polls the existing usage reader at an
interval and, when usage has dropped and the plan and consent still hold, starts another worker round over the cells it
has not sent. The command line gets the flag and its two limits. No new program start, no new network path.

A report without figures does not end the wait (FR-015): the run stays paused with `factory.usage_unknown` and asks again one
interval later. Only the reader's own refusal ends it (FR-006).

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new; the runner is Qt-free (`mg_core` side), the reader stays in `midigenesis_ws`

**Storage**: the run folder: `status.json` (gains `waiting` during a wait only), `events.log` (new event kinds)

**Testing**: CTest: `core.factory_reset_wait` (planted route, planted readings, planted clock) and
`cli.factory_reset_wait` (midigenesis_ws with the fake Claude program); the existing factory tests unchanged

**Target Platform**: Windows x64 (primary), Linux x64, macOS arm64

**Project Type**: command-line tool over a core library

**Performance Goals**: STOP or PAUSE seen within 5 seconds (checked every second)

**Constraints**: without the flag every stored byte and output is unchanged; at most one use of the reader per interval

**Scale/Scope**: one source file of the runner, the watch, the CLI, two tests, one docs section

## Constitution Check

| Principle | Result |
|-----------|--------|
| I Native toolchains | Pass: standard C++20, no platform code |
| II Local-first, deterministic core | Pass: the runner stays Qt-free; the clock and the reader are injected |
| III Safe optional integrations | Pass: opt-in, announced, consent checked again, no resend, no switch, no silent fallback |
| IV MIDI correctness | Not touched |
| V Proportionate verification | Pass: planted faults for each rule; the batch gate runs the rest |
| VI Honest claims | Pass: mocks are recorded as mocks; the real reset is not claimed as tested |
| VII Privacy | Pass: nothing new is read; the event holds figures only |

Checked again after the design below: no change.

## Project Structure

### Documentation (this feature)

```text
specs/3910-mg-3910-factory-wait-for-reset/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/wait-for-reset.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/factory.h        # RunOptions: the flag, interval, maximum, tick; codes
src/ai/factory/factory_run.cpp          # the wait loop between worker rounds
src/ai/factory/factory_watch.cpp        # a waiting live runner is not an ended run
src/cli/factory_batch_cli.cpp           # options, refusals, help, status lines
src/cli_ws/factory_host.cpp             # marks a refusal of the reader that is never asked again
include/midigenesis/ai/cli_send_guard.h # that mark on a usage reading
docs/cli/README.md
tests/core_standalone/factory_reset_wait_check.cpp
tests/cli/factory/test_factory_reset_wait.cpp
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt
```

**Structure Decision**: extend the existing runner; no new module, because the wait must share the runner's lock, start
gate and work list.

## Complexity Tracking

No violations.
