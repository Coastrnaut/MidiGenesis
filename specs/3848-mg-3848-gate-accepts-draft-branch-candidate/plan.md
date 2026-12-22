# Implementation Plan: Quality gate accepts a candidate that targets a draft branch

**Branch**: `feat/g-findings-2` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3848-mg-3848-gate-accepts-draft-branch-candidate/spec.md`

## Summary

`evaluate.gate` (src/mcp/tools/evaluation_tools.cpp) gains an optional `branch` argument. With `branch`, the handler reads
that branch's snapshot and main's head snapshot from the bound song workspace (`ToolContext::songWorkspace`), runs
`analysis::hardGate` on the branch score with main's score as `lockReference`, and answers in the existing shape plus
`branch`, `promoted: false` and a `promotion` statement, with `lock_reference: "main"`. Without `branch` the session
target works as before. The handler never writes. The workspace service already refuses agent writes to main.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (mcp tools, workspace service, analysis hard gate); no Qt; no network

**Storage**: song workspace (read only)

**Testing**: new Qt-free check `mcp_gate_draft_branch_check` in mg_core_tests, CTest `mcp.gate_draft_branch`; existing
`test_mcp_evaluation` and `mcp_chord_snap_gate_check` keep passing; interface index regenerated (tool schema change)

**Target Platform**: Windows x64 (record), Linux, macOS

**Project Type**: library (local stdio MCP server tools)

**Performance Goals**: same as a session gate (one extra snapshot read)

**Constraints**: read-only; no promotion; session-target answers unchanged

**Scale/Scope**: one handler, one schema, one test

## Constitution Check

- Studio 2.0 human control: promotion stays with the person; the gate writes nothing. PASS.
- III safe integrations: local MCP only; no shell/network/file tools added. PASS.
- V proportionate verification: equality with the session gate, a lock failure fixture and a planted promotion. PASS.

Re-check after design: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3848-mg-3848-gate-accepts-draft-branch-candidate/
├── plan.md, research.md, data-model.md, quickstart.md, contracts/evaluate-gate-branch.md, tasks.md
```

### Source Code (repository root)

```text
src/mcp/tools/evaluation_tools.cpp                     # gate(): branch target; schemas
tests/core_standalone/mcp_gate_draft_branch_check.cpp  # new check
tests/mcp/CMakeLists.txt or tests/generators/CMakeLists.txt  # registers mcp.gate_draft_branch (beside the other mcp core checks)
tests/resources/generated/reference/interfaces/interface-index.json  # regenerated
```

**Structure Decision**: extend the one existing tool rather than add a new tool, so callers keep one gate.

## Complexity Tracking

None.
