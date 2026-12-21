# Implementation Plan: Engines know where phrases and sections end, and use it

**Branch**: `feat/g-engines-3` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

One Qt-free check program with two cases. It compiles small plans with a recording engine, with real engines and with a
planted position-blind engine. No product code changes.

## Technical Context

**Language/Version**: C++20. **Dependencies**: mg_core only. **Storage**: none.
**Testing**: CTest `backlog.r8_441.ac02` (told, seam) and `backlog.r8_441.ac03` (response).
**Constraints**: generators never read the seam report (MG-760); only the test does.

## Constitution Check

| Principle | Result |
|---|---|
| Qt-free, deterministic core | Pass: test only |
| Compatibility | Pass: no output changes |
| Honest claims | Pass: E17 null stated, no benefit claimed |
| Tests can fail | Pass: planted blind engine, plan without cadence |

No violation before or after the design.

## Project Structure

```text
tests/core_standalone/position_response_check.cpp   both cases
tests/generators/CMakeLists.txt                     registration
```
