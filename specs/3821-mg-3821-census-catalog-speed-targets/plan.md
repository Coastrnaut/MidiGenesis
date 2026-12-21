# Implementation Plan: Reach the speed targets of the kill census and the catalog sufficiency check

**Branch**: `feat/g-perf-bench` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3821-mg-3821-census-catalog-speed-targets/spec.md`

## Summary

Both tests spend their time starting child programs. They start them directly through the platform's bounded child run
instead of a command shell, the census runs three songs of a shard side by side, and both declare their processes to CTest.
A small shared tally check makes a skipped case fail.

## Technical Context

**Language/Version**: C++20, CMake

**Primary Dependencies**: `mg::platform::runBounded` (exists, MG-1027); the SQLite store for the census

**Storage**: test work folders only

**Testing**: CTest: the five named tests

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: test programs

**Performance Goals**: 70 s for the longest shard, 90 s for the catalog check, in a gate

**Constraints**: at most 4 child programs per test at once; no case, assertion or expected value changes; product unchanged

**Scale/Scope**: two test programs, one test header, two registrations

## Constitution Check

- **I Native toolchains**: C++ and CMake only. PASS.
- **II Local-first, deterministic core**: the product is untouched; seeds and cases stay. PASS.
- **III Safe optional integrations**: no provider, no network. PASS.
- **IV MIDI correctness**: not touched. PASS.
- **V Proportionate, honest verification**: a skipped case fails; misses are recorded as misses; no best of several. PASS.
- **VI No unsupported claims**: the gate's times are claimed only from a gate log. PASS.
- **VII Privacy**: nothing personal is read or written. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3821-mg-3821-census-catalog-speed-targets/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- checklists/requirements.md, checklists/speed.md
`-- evidence/timing.md, evidence/planted.md
```

No contracts folder: the tests expose nothing to users.

### Source Code (repository root)

```text
tests/cli/studio/case_tally.h                    required and run counts by kind; shortfall text; self check
tests/cli/studio/script/kill_census.cpp          direct start, songs side by side, tally, time reading
tests/cli/studio/catalog/catalog_check.cpp       direct start, tally from the catalog, time reading
tests/cli/CMakeLists.txt                         PROCESSORS 3 for the four shards
tests/cli/studio/catalog/catalog.cmake           PROCESSORS 4
```

**Structure Decision**: one header for the tally, because both tests need the same rule and the same self check.
