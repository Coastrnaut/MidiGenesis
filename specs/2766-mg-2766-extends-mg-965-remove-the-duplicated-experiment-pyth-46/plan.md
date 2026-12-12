# Implementation Plan: Five input-builder step scripts readable and first in order (MG-2766)

**Branch**: `feat/mg-1083-2739-python-retire` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`tests/governance/r8/input_builders.cmake` (cmake -P) reads `scripts/experiments/eNN/analysis.py` as text and applies
the rules lines, steps, cpp-file, analyze, import (to the five) and order (to all 42). It runs planted copies written
to its work folder (one per rule) and passes only when the real tree is clean and every planted copy is refused with
its rule. Registered as `backlog.r8_493.ac01`; `backlog.r8_493.ac02` reuses MG-2765's driver (already registered).

## Technical Context

**Language/Version**: CMake 3.25+ script mode; **Dependencies**: none; **Testing**: CTest label `governance`
**Target Platform**: Windows, Linux, macOS (portable script) | **Performance Goals**: under 5 s (42 small files)
**Constraints**: no change under `scripts/`, `specs/965-*`, `tests/governance/portability/`; no Python run
**Scale/Scope**: 1 driver, 1 registration, a test-audit row

## Constitution Check

Qt-free core untouched; offline; CMake tooling (no Python); Spec Kit folder of MG-965 untouched. Pass (pre and post
design).

## Project Structure

```text
tests/governance/r8/input_builders.cmake   driver (FR-001..FR-005)
tests/governance/CMakeLists.txt            backlog.r8_493.ac01 registration
```

**Structure Decision**: the driver takes `-DREPO=<root> -DWORK=<dir>` and an optional `-DSCRIPTS=<folder>` (default
`${REPO}/scripts/experiments`) so the planted runs reuse the same rule functions on a copied folder.
