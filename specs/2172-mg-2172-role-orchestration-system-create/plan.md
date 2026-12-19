# Implementation Plan: The critic's tools include the critique check and the MGL grammar, and every role is accounted for in a run (MG-2172)

**Branch**: `feat/g-misc-small` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2172-mg-2172-role-orchestration-system-create/spec.md`

## Summary

The independent critic's role tool set gains two read-only registry tools: `evaluate.critique_support` (MG-747), offered
only in the workspace binding as a song-bound tool whose project is the bound song, and `mgl.grammar` (MG-751), offered in
both bindings. The coordinator's session record gains a `role_dispatch` section that names every one of the 20 built-in
role profiles once, as dispatched or never run with a reason, and a completeness check over that section.

## Technical Context

**Language/Version**: C++20 (MSVC, the repo's CMake presets)
**Primary Dependencies**: mg_core (orchestration, role tool table), mg_mcp (in-app registry, role tool bridge)
**Storage**: N/A (in-memory session record; the song workspace is read only)
**Testing**: CTest via `mg_core_tests` standalone programs; regenerated goldens of the tool-safety census and propose-only runs
**Target Platform**: Windows x64 (record), Linux and macOS (development)
**Project Type**: desktop app + CLI + MCP server; this feature touches the core library and the MCP tool layer
**Performance Goals**: no measurable change; two more tool definitions in the critic's request
**Constraints**: mg_core stays Qt-free and offline; at most 16 tools per role (owner limit 20); no benefit claimed until measured
**Scale/Scope**: 20 role profiles, 1 changed role set, 1 new JSON section

## Constitution Check

- I Native toolchains: no build-system change beyond one test program. PASS
- II Local-first, offline, deterministic core: the dispatch section is computed from the session state; no network. PASS
- III Safe optional integrations: both tools are read only; the bridge binds the song, the model never names a project,
  session or path. PASS
- IV Verified MIDI correctness: no MIDI change. PASS
- V Proportionate verification: two named acceptance tests plus regenerated goldens. PASS
- VI No unsupported claims: no quality or benefit claim for the new tools (MG-375 rule). PASS
- VII Provenance and privacy: the statistics-only scope is unaffected (neither tool returns notes). PASS

## Project Structure

### Documentation (this feature)

```text
specs/2172-mg-2172-role-orchestration-system-create/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/role-dispatch.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/coordinator.h   # roleDispatchJson(), roleDispatchProblems()
src/orchestration/coordinator.cpp                  # role_dispatch section in toJson()
src/orchestration/roles/role_tools.cpp             # independent_critic set
include/midigenesis/mcp/role_tools.h               # kSongBoundTools
src/mcp/tools/role_tools.cpp                       # classifyTool, chart-only plain answers
src/mcp/tools/critique_check_tools.cpp             # bound-song facts
tests/core_standalone/critic_tools_dispatch_check.cpp
tests/core/CMakeLists.txt                          # the two backlog.cap_0536 tests
tests/cli/studio/toolsafety/census.golden.json     # regenerated
tests/r6/toolsafety/propose_only/propose-only.golden.json  # regenerated if the critic's step changes
```

**Structure Decision**: existing layout; one new standalone check program in `mg_core_tests`, linked with mg_mcp.

## Complexity Tracking

No constitution violations.
