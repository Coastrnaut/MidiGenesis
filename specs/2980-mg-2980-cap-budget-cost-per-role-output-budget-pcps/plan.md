# Implementation Plan: Per-role output budget with planned and granted allowances (MG-2980)

**Branch**: `feat/r7-g135-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free plan grants each role, in plan order, an output allowance out of the session output limit (granted, reduced
to the rest, or skipped with a reason) and shows planned and granted per role as JSON (`mg.role_output_budget/1`) and
card lines. A provider wrapper, `RoleOutputBudgetProvider`, reserves each request's output (`maxTokens`) against its
role's remaining grant (the request's `role` label) before calling the inner provider, and refuses with a
LimitExceeded failure and nothing sent otherwise. A check program judges the product plan and guard with one oracle and
rejects three planted faults.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: mg_core (core Json/Result, ai provider interface)
**Testing**: CTest `orchestration.role_output_budget` (mg_core_tests program `role_output_budget_check`) with a counting
mock provider (isMock true, never counted as a real model)
**Constraints**: offline, deterministic, Qt-free; no provider call, no spend; thread-safe guard (one mutex)

## Constitution Check

- Qt-free core and offline default: mg_core unit; mock provider only in tests. PASS.
- Budget rules (reserve before send, refuse over cap, no automatic resend): the guard reserves first, refuses before the
  inner send, never retries. PASS.
- Stored data: an entry without `minimum` reads minimum = planned (FR-005). PASS.
- No CLI command, MCP tool or metric row; schema literal goes in the interface index. PASS.
- GUI display of the card is slot 8's (reported as a split). PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/role_output_budget.h   # new
src/orchestration/role_output_budget.cpp                 # new (globbed into mg_core)
tests/core_standalone/role_output_budget_check.cpp       # new check program
tests/core/CMakeLists.txt                                # registration (shared)
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # one sorted row (shared)
tests/resources/generated/reference/interfaces/interface-index.json  # regenerated (shared)
```

## Complexity Tracking

None.
