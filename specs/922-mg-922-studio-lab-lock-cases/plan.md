# Implementation Plan: `studio lab lock-cases` and `studio auto log --trace` (MG-922)

**Branch**: `feat/mg-920-923-analysis-outputs` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Two seeded or derived experiment inputs move from Python to the Qt-free core. (1) The E06 and E60 frozen case sets:
an exact header-only port of CPython 3.12 random.Random (include/midigenesis/analysis/py_random.h: MT19937 with
CPython's string-seed version 2, init_by_array, getrandbits, _randbelow, randrange, shuffle) drives
src/analysis/lock_cases.cpp (`e06Cases`, `e60Cases`, `casesSha256`), printed by the new `studio lab lock-cases`.
(2) The E29 trace: src/analysis/auto_trace.cpp (`autoTrace`, `autoTraceCensus`) builds e29 `summary`, `best_trace`,
`share`, `auc`, `first_full`, `stop_index(("D",))` and `plan_level` from the decision records `studio auto log`
already prints; `auto log` gains `--trace`, `--trace-budget` and `--census-runs`. Equivalence: the committed
cases.json files and the unchanged make_cases(); the unchanged e29 functions run on real `auto log` output of offline
runs on a development plan pin an oracle the CLI test compares with.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); Python 3.12 (`python -I`) only for the oracle from unchanged e29
and the make_cases() comparison
**Primary Dependencies**: mg_core (Json, sha256), orchestration decision log (command file only), mg_studio_cli
**Storage**: none; oracle under tests/fixtures/r7/auto_trace/
**Testing**: `core.r7_lock_cases` (CPython random vectors, both case sets against the committed cases.json),
`core.r7_auto_trace` (hand-built records: objective order, padding, constant curve, nulls, census),
`cli.r7_lock_cases` (both hosts, cases.json equality, refusals), `cli.r7_auto_trace` (condition-9 key presence on a
real offline run, evaluations = the log's check steps, oracle comparison, census, hosts, refusals)
**Target Platform**: Windows x64
**Project Type**: core analysis + CLI command + CLI option
**Performance Goals**: case sets in milliseconds; the trace is linear in the records
**Constraints**: Qt-free core; offline; no clock/host/path; `auto log` output unchanged without `--trace`
**Scale/Scope**: about 450 lines C++ (with the random port), 450 lines of tests

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass |
| II Offline, deterministic core | pass: the only randomness is the fixed-seed CPython-compatible draw |
| III Modular engines | pass: engines untouched |
| IV Verified MIDI correctness | n/a: no MIDI written |
| V Test-first, evidence | pass: four CTests, oracle, equivalence log |
| VI Honest quality claims | pass: values equal the Python they replace; no new metric |
| VII Provenance, privacy | pass: development inputs only |

Post-design re-check: unchanged (pass).

## Project Structure

```text
specs/922-mg-922-studio-lab-lock-cases/  spec, plan, research, data-model, quickstart, equivalence, contracts/, checklists/, tasks
include/midigenesis/analysis/py_random.h, lock_cases.h, auto_trace.h; src/analysis/lock_cases.cpp, auto_trace.cpp
src/cli/studio_lab_lock_cases.cpp; src/cli/studio_auto.cpp (auto log --trace); src/cli/studio_core.cpp (option map)
src/cli/studio_core.h, src/cli/studio_commands.cpp (registration)
tests/r7/analysis_outputs/lock_cases_check.cpp, lock_cases_cli.cmake, auto_trace_cli.cmake (analysis_outputs.cmake)
tests/fixtures/r7/auto_trace/oracle.json
docs (generated): command catalog, studio action audit, studio client api block
```

**Structure Decision**: the random port is a separate header in mg_core (the repository-check copy in
tools/repo_check is int-seed only and outside mg_core); one feature directory covers both commands as the round plan
merged them.

## Complexity Tracking

None.
