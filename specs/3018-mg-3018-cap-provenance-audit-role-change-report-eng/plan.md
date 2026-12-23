# Implementation Plan: Role change report with changed bars, author and accept state (MG-3018)

**Branch**: `feat/r7-g135-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free report over the base song and a list of role changes (role, author, accept state, note patch). For each change
it computes the changed bars (start bar of every added and removed note, old and new start bar of every modified note,
with the song's meter through `TimeMap::tickToBar`) and changed tracks, groups the changes by role in first-appearance
order with the union of each role's bars, and writes JSON (`mg.role_change_report/1`) and a text line per change.
Missing author or accept state is `not_recorded`. A check program judges the product report with one oracle and rejects
three planted wrong reports.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: mg_core (Composition, TimeMap, NotePatch and notePatchFromJson)
**Testing**: CTest `orchestration.role_change_report` (mg_core_tests program `role_change_report_check`)
**Constraints**: offline, deterministic, Qt-free; read only (the base song is const and compared byte for byte)

## Constitution Check

- Qt-free core, offline: PASS. Read only, no lock or song change: PASS.
- Stored data replays unchanged: missing fields shown `not_recorded`, never refused (FR-004). PASS.
- No CLI command, MCP tool or metric row; schema literal in the interface index. PASS. GUI part is slot 8's split. PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/role_change_report.h   # new
src/orchestration/role_change_report.cpp                 # new (globbed into mg_core)
tests/core_standalone/role_change_report_check.cpp       # new check program
tests/core/CMakeLists.txt                                # registration (shared)
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # one sorted row (shared)
tests/resources/generated/reference/interfaces/interface-index.json  # regenerated (shared)
```

## Complexity Tracking

None.
