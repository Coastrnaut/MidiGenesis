# Implementation Plan: Role commitment record with declared cross-track dependencies (MG-3055)

**Branch**: `feat/r7-g135-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free role commitment record beside the MG-1259 role-task schedule. Each role task commits its write tracks, its
merge position and (optionally) the tracks it depends on. `checkRoleCommitments` classes every declared dependency as
met (base song or the last earlier writer) or unmet (`missing_track`, `later_writer`, `self_dependency`), gives one
finding per unmet dependency and a verdict. A role without `depends_on` is "not declared" and the record is written
back unchanged. A check program runs the real check and three planted faulty checks through one oracle table and must
reject every planted check.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: mg_core (core Json, Result)
**Storage**: JSON record and report, schema literal `mg.role_commitments/1`
**Testing**: CTest `orchestration.role_commitments` (mg_core_tests program `role_commitments_check`)
**Constraints**: offline, deterministic, Qt-free, read/analyze only (no song change, no provider, no spend)
**Scale**: a batch has at most a few dozen role tasks; the check is quadratic in roles, which is negligible

## Constitution Check

- Principle I (Qt-free core): new unit in src/orchestration (mg_core); the test links mg_core only. PASS.
- Offline default: no network, provider or spend. PASS.
- Locks and transactional changes: the record is read only; no song is changed. PASS.
- Stored data replays unchanged: a missing `depends_on` takes the old route and is not added on write (FR-004). PASS.
- No new CLI command or MCP tool; the new schema literal goes in the interface index. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/orchestration/role_commitments.h   # new: record, parse, write, check
src/orchestration/role_commitments.cpp                 # new (globbed into mg_core)
tests/core_standalone/role_commitments_check.cpp       # new check program (oracle + planted checks)
tests/core/CMakeLists.txt                              # registration (shared)
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # one sorted row (shared)
tests/resources/generated/reference/interfaces/interface-index.json  # regenerated (shared)
```

## Complexity Tracking

None.
