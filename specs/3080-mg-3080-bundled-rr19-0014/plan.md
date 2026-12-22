# Implementation Plan: MG-3080 honest cost cells in the audit export

**Branch**: `feat/r7-g032-export` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

`studio audit export` gains a `cost` block in its result. A pure Qt-free function computes it from the audit, the
person's prices and the ceilings the person passes per call; the studio command reads the optional `reservations`
parameter, refuses bad entries with exit 2, and adds the block. The JSON-lines file is untouched.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (`ai::estimateCost`, `ai::SessionAudit`, `Json`)
**Storage**: none (reads the audit file only)
**Testing**: CTest; core test program `mg3080_audit_cost_check` (`backlog.rr19_0014.ac01`), the existing `cli.r6_audit_export`
**Target Platform**: Windows x64 (Linux and macOS build the same Qt-free code)
**Project Type**: CLI host (midigenesis_studio_core) over the Qt-free core
**Performance Goals**: linear in the audit's records (at most kMaxAuditRecords)
**Constraints**: Qt-free, offline, no provider, 0 USD; export file bytes unchanged
**Scale/Scope**: one function, one parameter, one result block

## Constitution Check

- Qt-free core: the function lives in mg_core under src/ai; no Qt include. PASS
- Offline by default, no spend: the review reads a recorded audit; no provider is constructed. PASS
- Honest evidence (no invented numbers): unknown costs are never shown as numbers or bounded without a ceiling. PASS
- Historical fixtures preserved: the MG-677 golden is unchanged; the catalog schema change is additive. PASS

## Project Structure

### Documentation (this feature)

```text
specs/3080-mg-3080-bundled-rr19-0014/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/cost-block.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/audit_cost.h        # AuditCostReview, auditCostReview(), toJson
src/ai/audit_cost.cpp                      # the computation
src/cli/studio/studio_audit.cpp            # params.reservations, result.cost, catalog schemas
tests/core_standalone/mg3080_audit_cost_check.cpp
tests/core/CMakeLists.txt                  # backlog.rr19_0014.ac01
```

**Structure Decision**: core function plus a thin command change, so the answer key is checked without a process and
the shipped host is checked once.

## Complexity Tracking

None.
