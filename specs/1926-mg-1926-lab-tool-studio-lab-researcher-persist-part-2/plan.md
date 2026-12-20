# Implementation Plan: Metric oracle independence with a hand-checked planted value

**Branch**: `feat/g-lab-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

Add a `hand <song.json>` mode to `mg_oracle_metric_family` that prints the oracle's own family values for one planted
song, and extend `governance.oracle_independence` to run it on a hand-written song and compare two values with the
hand working stored beside the song (plus a wrong-value case that must be reported). Link checks are unchanged.

## Technical Context

**Language/Version**: C++20 (oracle, standard library only); CMake script mode (test driver)
**Primary Dependencies**: none new
**Storage**: one JSON fixture, tests/oracles/metric_family/hand/planted_song.json
**Testing**: `governance.oracle_independence` (extended); `oracle.metric_families` unchanged as a regression check
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: test oracle
**Performance Goals**: the extra step runs in under a second
**Constraints**: the oracle links no product code (the test itself proves it); no product metric or CHART change
**Scale/Scope**: one mode, one fixture, one test extension

## Constitution Check

- I: C++ and CMake only. PASS
- V Proportionate, honest verification: an independent oracle is checked against hand values, with a negative case. PASS
- VI No unsupported claims: the pass line names exactly what was checked. PASS
- Metric versioning (decision 325): no metric code or value of the product changes. PASS

## Project Structure

```text
tests/oracles/metric_family/main.cpp, checks.{h,cpp}   # `hand` mode (runHand)
tests/oracles/metric_family/hand/planted_song.json     # song + expected values + working
tests/oracles/OracleIndependenceTest.cmake             # step 4: hand-checked planted value
tests/oracles/CMakeLists.txt                           # pass -DMETRIC_ORACLE, -DHAND; pass regex
```

**Structure Decision**: extend existing files; one new fixture file.

## Complexity Tracking

None.
