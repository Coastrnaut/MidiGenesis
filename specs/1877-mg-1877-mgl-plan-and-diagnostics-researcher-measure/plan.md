# Implementation Plan: Set sizes beside set-versus-set results (MG-1877)

**Branch**: `feat/r7-g049-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`studio stats association` (src/cli/studio/studio_stats.cpp) for `auc` and `cliff` with `high`/`low` adds
`n_high = |numbersOf(high)|` and `n_low = |numbersOf(low)|` to the result beside `estimate`. The stats.py parity oracle
(tests/r6/runner/test_stats_parity.py) adds the same two keys. The committed capture
tests/r6/stats/r7/captures/association-auc.json gains the keys (it is the real host's result). New test
`cli.compare_states_n` (tests/r6/stats/compare_states_n.cmake) runs the command on both hosts for auc and cliff,
checks both counts, and checks that a copy without them is caught.

## Technical Context

**Language/Version**: C++20, CMake script tests
**Primary Dependencies**: midigenesis_ws and midigenesis_studio_core (studio hosts), mg::xstats
**Storage**: none
**Testing**: `cli.compare_states_n` (new), `cli.r7_stats_association` (capture), parity oracle
**Target Platform**: Windows x64 (Linux/macOS identical)
**Project Type**: CLI
**Performance Goals**: none
**Constraints**: catalog and interface index unchanged; other association methods byte-identical; offline, 0 USD
**Scale/Scope**: about 4 lines of C++, 1 oracle line, 1 capture, 1 test

## Constitution Check

- Qt-free core untouched (the studio command is in the studio CLI layer). PASS
- Fixture/capture change explicit (association-auc.json gains two keys, named in the report). PASS
- No provider, 0 USD. PASS

## Project Structure

```text
src/cli/studio/studio_stats.cpp            auc/cliff high-low branch: n_high, n_low (shared, slot 3's studio area)
tests/r6/runner/test_stats_parity.py       oracle: the same two keys
tests/r6/stats/r7/captures/association-auc.json   capture gains the two keys
tests/r6/stats/compare_states_n.cmake      the new test
tests/cli/CMakeLists.txt                   registration (shared, one block)
```

## Complexity Tracking

None.
