# Implementation Plan: MG-2367 MCP connection readiness steps (extends MG-198)

**Branch**: `feat/r7-g007-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2367-mg-2367-extends-mg-198-mcp-host-configuration-privacy-provider-conse/spec.md`

## Summary

`midigenesis_mcp --print-config` (MG-198) gains a four-step "connection readiness" section at the end of its stdout text. The
steps and their states come from the request alone (the existing build-tree rule decides the install step). The section is built
by a new pure function in the existing host configuration generator, and checked by a new Qt-free CTest `backlog.r8_094.ac01`
whose oracle also rejects two planted outputs (MG-198 output without the section; install step "ready" for a build-tree path).
The MCP guide gets a short paragraph (AC-2).

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets)

**Primary Dependencies**: mg_mcp (host_config.cpp), mg_core Json; no Qt

**Storage**: N/A (stdout text only)

**Testing**: CTest; Qt-free test program `mg2367_readiness_check` in the mg_core_tests multi-call runner, linked to mg_mcp

**Target Platform**: Windows x64 of record; Linux and macOS development builds (the build-tree rule is path text only)

**Project Type**: CLI tool (stdio MCP server's configuration printer)

**Performance Goals**: N/A (a few lines of text)

**Constraints**: no I/O, no process start, no network; MG-198 text above the new section byte-identical; refusals unchanged

**Scale/Scope**: 1 header function + 1 struct, ~60 lines of generator code, 1 test program, 1 README paragraph

## Constitution Check

- I Native toolchains: C++/CMake only. Pass.
- II Local-first offline core: pure text generation, zero outbound connections, mg_core untouched. Pass.
- III Safe optional integrations: never edits a host file, never starts a host. Pass.
- V Proportionate verification: one targeted test with two planted faults; MG-198 tests rerun. Pass.
- VI No unsupported claims: the handshake step is always `not observed`. Pass.
- VII Privacy: the text holds only paths the person passed in. Pass.

Re-check after design: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/2367-mg-2367-extends-mg-198-mcp-host-configuration-privacy-provider-conse/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/readiness-section.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mcp/host_config.h   # ReadinessStep, connectionReadiness(), renderReadiness()
src/mcp/host_config.cpp                 # implementation; renderHostConfig appends the section
tests/mcp/mg2367_readiness_check.cpp    # Qt-free check, modes none (single run)
tests/privacy_provider_r7.cmake         # registers backlog.r8_094.ac01 (group file of this slot)
docs/mcp/README.md                      # AC-2 paragraph in the host configuration part
```

**Structure Decision**: extend the MG-198 generator in place; the test lives in tests/mcp but is registered from this group's
`tests/privacy_provider_r7.cmake` so tests/mcp/CMakeLists.txt (slot 3's area) is not touched.

## Complexity Tracking

None.
