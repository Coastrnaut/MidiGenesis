# Implementation Plan: Repair inside protected scope refused

**Branch**: `round8/mg-1054-1058-findings` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1057-mg-1057-repair-inside-protected-scope-refused/spec.md`

## Summary

A small Qt-free repair path for findings that carry a repair preview (MG-1055 `note.hanging`): build the repaired
copy in memory, refuse it when `orch::lockViolations(original, copy)` is non-empty (note, track, chord, section and
MG-443 region locks; fail closed on malformed region locks) or when the field-by-field diff reaches outside the
finding's scope, and otherwise return the copy with both canonical hashes and a one-line diff. A separate scope check
validates any caller-made copy against a finding. The input song is never modified.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core orchestration (`orch::lockViolations`), core (score, json, `sha256Hex`), analysis
(MG-1054 `Finding`), shell (placed beside the inspector, which already reads region locks)

**Storage**: N/A

**Testing**: new `core.findings_repair` (tests/core_standalone/findings_repair_check.cpp): locked fixtures (region,
note, track, chord, malformed region value), in-scope repair, planted one-tick outside edit, other-track edit, no
target, no preview, no change; independent event diff written in the test (not the product diff)

**Target Platform**: Windows x64 record; Linux/macOS dev

**Project Type**: library

**Performance Goals**: one copy and one lock comparison per request

**Constraints**: Qt-free; no exemptions; input never modified (checked by hash in every test)

**Scale/Scope**: 1 header, 1 source, 1 test, 1 cmake fragment

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I | portable C++ | PASS |
| II | offline, deterministic | PASS |
| III | shell (top of mg_core) uses orchestration and analysis; no new module cycle (analysis does not include it) | PASS |
| IV | locks fail closed (constitution IV: immutable regions across all engines) | PASS |
| V | tests with independent diff and hashes | PASS |
| VI | refusal states the exact lock; no claim of fixing locked material | PASS |
| Studio rules | lock checks reuse the workspace's rule; only a person changes locks; no commit here | PASS |

## Project Structure

```text
include/midigenesis/shell/findings_repair.h
src/shell/findings_repair.cpp
tests/core_standalone/findings_repair_check.cpp
tests/findings_repair.cmake
```

**Structure Decision**: shell, not analysis, so analysis does not depend on orchestration (keeps the module graph
acyclic for the MG-1006 census); the plan entry names only "findings repair path".

## Complexity Tracking

None.
