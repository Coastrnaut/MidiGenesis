# Implementation Plan: Per-role rejection rate and pass^k report

**Branch**: `feat/mg-1273-1281-evidence-arms` (ledger MG-1274) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A new `mg_evidence role-passk` command reads JSON-lines run records, groups them by role and task (brief, seed),
computes per-role rejection rate, pass^k (unbiased C(c,k)/C(n,k)) and pass@k (contrast), and writes a canonical report.
Pure C++ in the existing mg_evidence tool; tested by CMake scripts on planted fixtures with a hand-computed expected
report and planted refusals.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_evidence_lib (cli.h, canonjson.h), mg_core Json
**Storage**: input record file, output report file | **Testing**: CTest `evidence.r8_role_passk`,
`evidence.r8_role_passk_refusals` (cmake -P scripts) | **Target**: Windows x64 of record; Linux/macOS CI
**Project Type**: CLI tool | **Constraints**: offline, no provider, reads only the named file
**Scale/Scope**: one source file (~200 lines), two test scripts, a few fixtures

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++/CMake; no Python added (owner rule: tooling is C++) |
| II Offline, deterministic | Pass: file in, canonical file out |
| V Test-first | Pass: expected report hand-computed before the code; planted pooled/any-of-k values must differ |
| VI Honest claims | Pass: pass@k labelled as contrast, never reported as pass^k |
| VII Privacy | Pass: records hold ids and counts only |

Post-design: unchanged.

## Project Structure

```text
tools/evidence/role_passk.cpp            # command role-passk
tools/evidence/commands.h, commands.cpp  # one factory line each
tools/evidence/CMakeLists.txt            # source list
tests/evidence/role_passk/check.cmake, refusals.cmake, fixtures/
tests/evidence/CMakeLists.txt            # two add_test lines
```

## Complexity Tracking

None.
