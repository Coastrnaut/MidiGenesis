# Implementation Plan: MCP resources offered and read only under a read-only grant (MG-2366)

**Branch**: `feat/r7-g134-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2366-mg-2366-extends-mg-196-mcp-permissions/spec.md`

## Summary

Each resource entry (the four fixed resources and the project-summary template) declares the one read capability that
gates it. The resource list and the template list are built from the server's permission policy and offer only entries
whose capability is granted; the read path uses the same declared capability, so a URI is answered only when it is
offered. With the default policy every read capability is granted, so the replies are byte-identical to MG-196/MG-197.
A new Qt-free check program proves the rule, the read-only declaration and a planted revert.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang/Apple Clang on the development platforms)

**Primary Dependencies**: mg_mcp (toolservice layer, Qt-free), mg_core JSON

**Storage**: N/A (resources are compiled-in text; nothing read from disk)

**Testing**: CTest; one mg_core_tests program `resource_grant_check`, test `backlog.r8_093.ac01`

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: desktop application with CLI and MCP servers; this change is in the MCP library

**Performance Goals**: N/A (5 entries, constant work per list)

**Constraints**: Qt-free; no tool or capability added; default output byte-identical (stdio goldens unchanged)

**Scale/Scope**: 3 source files and 1 header changed, 1 test program added

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: plain C++20 in an existing library; no platform code. PASS
- II. Offline deterministic core: mg_core untouched; mg_mcp stays Qt-free and network-free. PASS
- III. Safe integrations: no provider, transport, shell, file, network or code tool; no new capability. PASS
- IV. MIDI correctness: not touched. PASS
- V. Proportionate verification: one focused test with a planted fault, plus the existing mcp suites. PASS
- VI. Honest claims: the test states what it checks; nothing is claimed about real clients. PASS
- VII. Privacy: the audit is unchanged; resource reads record nothing new. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2366-mg-2366-extends-mg-196-mcp-permissions/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/resource-grants.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mcp/resources.h   # StaticResource gains `capability`; list functions take the policy
src/mcp/resources.cpp                 # table capabilities, filtered lists, read uses the declared capability
src/mcp/protocol/server.cpp           # passes options_.permissions to the two list calls
tests/mcp/resource_grant_check.cpp    # new: backlog.r8_093.ac01 (modes: check, planted)
tests/mcp/CMakeLists.txt              # registers the program and the test
```

**Structure Decision**: the rule lives in the shared MCP library so the command-line and workspace servers both get it.
Other callers of `resourceListJson()` keep compiling through a default-policy overload.

## Complexity Tracking

No constitution violations.
