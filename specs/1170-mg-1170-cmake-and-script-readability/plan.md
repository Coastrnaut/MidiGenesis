# Implementation Plan: CMake and script readability

**Branch**: `round8/specs` (spec folder `specs/1170-mg-1170-cmake-and-script-readability`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1170-mg-1170-cmake-and-script-readability/spec.md`

## Summary

Add header comments to the 42 `cmake/*.cmake` files and the non-exempt `scripts/experiments/**/*.py` files, list
`cmake/gate.cmake`'s 28 functions and 5 macros in its header, and guard all three with a new Qt-free
`mg_repo_check script-headers` subcommand (`governance.script_headers` and `_negative`). Apply RP-226 work packets
WP1-WP4 now (remove `smf.py`; plain string steps in e02/e31/e63; explicit input files in e11/e13/e48; split or move
branchy steps in e10/e29/e52/e57), each proven byte-identical on its entry test. WP5-WP10 are listed as deferred with
their retention rule and trigger.

## Technical Context

**Language/Version**: C++20 (`mg_repo_check`), CMake comments, Python step scripts (edits only; no new Python file)

**Primary Dependencies**: RP-226 (research/paper 6a5c2cd83), RP-227 routing, MG-1083 (C++ commands), existing `mg_evidence entry analyze`

**Storage**: `tests/governance/script_headers/exempt.txt` (`path<TAB>reason`), planted files `tests/governance/script_headers/planted/`

**Testing**: `governance.script_headers`, `governance.script_headers_negative`; entry tests `research.r6_e02`, `_e10`, `_e11`, `_e13`, `_e29`, `_e31`, `_e48`, `_e52`, `_e57`, `_e63`; gate tests and a planted-feature gate dry run

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: readability cleanup plus a governance check

**Performance Goals**: check under 10 s

**Constraints**: no edit to frozen, registration, lane or record files (exempt list); byte-identical entry outputs; no regex in the check; no new Python

**Scale/Scope**: 42 CMake files, about 53 Python files (RP-226), 10 step scripts changed, 1 removal

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | check in C++; no Python added (CLAUDE.md rule) |
| II Deterministic | PASS | byte-identical entry outputs before/after |
| V Test-first evidence | PASS | planted failures; before outputs captured first |
| VII Provenance | PASS | frozen/pinned files exempt and never edited |

## Project Structure

```text
specs/1170-mg-1170-cmake-and-script-readability/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/script-headers-check.md
└── tasks.md

tools/repo_check/checks/script_headers.cpp
tests/governance/script_headers/{exempt.txt, planted/, script_headers.cmake}
cmake/*.cmake (header comments), cmake/gate.cmake (function list)
scripts/experiments/**/*.py (headers), e02/e31/e63/e11/e13/e48/e10/e29/e52/e57 analysis.py (WP2-WP4)
scripts/experiments/smf.py (removed), scripts/experiments/README.md, docs/cli/README.md (readers re-pointed)
```

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/script-headers-check.md](contracts/script-headers-check.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
