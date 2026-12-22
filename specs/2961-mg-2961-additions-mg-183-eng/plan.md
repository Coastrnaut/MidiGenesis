# Implementation Plan: MCP registration refuses code-execution tools; shipped registries proven clean (MG-2961)

**Branch**: `feat/r7-g131-roles` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2961-mg-2961-additions-mg-183-eng/spec.md`

## Summary

Add the code-execution word set to the MCP registry's registration check (names and capabilities only) through a new
exported predicate, and add one Qt-free check program with three modes that proves the refusal, the cleanliness of the
four shipped registries (forbidden words, approve/lock tools, merge/promote only under the grant, role sets of at most
20 read/analyze/propose tools) and that both planted faults are caught.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang CI)

**Primary Dependencies**: mg_mcp (Qt-free; links only mg_core)

**Storage**: none

**Testing**: CTest; program `forbidden_capability_check` in the `mg_core_tests` runner

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: desktop application plus Qt-free core library

**Performance Goals**: each test under 30 s

**Constraints**: `containsForbiddenToken` is unchanged (it also checks input property names in MG-183's tests); the
shipped tool list, MCP export and role-toolsets.md stay byte-identical; mg_core stays Qt-free

**Scale/Scope**: 15 words, 4 registries, 3 tests

## Constitution Check

- II Offline deterministic core: registry code is Qt-free and offline. PASS.
- III Safe optional integrations: tightens the MCP boundary (no shell, network, file or code tools). PASS.
- V Proportionate verification: one program, three modes, two planted faults. PASS.
- VI No unsupported claims: evidence for the residual's other parts is cited by test name, not re-claimed. PASS.

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2961-mg-2961-additions-mg-183-eng/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/registry-refusals.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mcp/tool_registry.h   # declares containsCodeExecutionToken; refusal comment names the new words
src/mcp/tool_registry.cpp                 # word set + checks in ToolRegistry::add (name, then capability)
tests/mcp/forbidden_capability_check.cpp  # new: modes code, shipped, planted
tests/mcp/CMakeLists.txt                  # registers backlog.mg_2961.ac01_{code_tools_refused,shipped_registries_clean,planted}
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # three rows (backlog.* is dropped by the core filter)
```

**Structure Decision**: the check sits beside the other MCP Qt-free checks in tests/mcp.

## Complexity Tracking

None.
