# Implementation Plan: Song workspace tool server over stdio end to end (W7-106)

**Branch**: `feat/g-flows-splits` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3839-mg-3839-mg-2199-stdio-tool-server-flow/spec.md` (MG-3839)

## Summary

One Qt guiless test program, `tests/mcp/ws_stdio_flow_test.cpp`, registered as CTest `mcp.ws_stdio_flow` in the
`mg_qt_tests` runner. It builds a fresh song workspace (one track, four unlocked notes) in a `QTemporaryDir`, then runs
one flow checker against a server command line: the real `midigenesis_ws_mcp --workspace <dir> --grant-propose`, or the
MG-968 stand-in `mg_core_tests mcp_buffering_standin --workspace <dir> --grant-propose` with `MG_MCP_STANDIN_REAL` set
to the real program and `MG_MCP_STANDIN_MODE` set to the planted mode. The checker is interactive (a `QProcess`, one
request written, then wait for the reply line with the same id, input kept open) and returns the first failing step and
its reason. The real run must pass; the faithful relay must pass; each planted mode must fail at its named step. The
user-flows table row W7-106 becomes covered by `mcp.ws_stdio_flow`. No product code changes.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang as in the presets)
**Primary Dependencies**: Qt 6 Core and Test (QProcess, QTemporaryDir), mg_core, mg_workspace_qt (workspace directory open)
**Storage**: the test's own temporary song workspace (SQLite through mg_workspace_qt)
**Testing**: CTest `mcp.ws_stdio_flow`, `QT_QPA_PLATFORM=offscreen`, TIMEOUT 300; `docs.user_flows` for the table row
**Target Platform**: Windows x64 (record), Linux and macOS CI
**Project Type**: test of an existing desktop/CLI product path
**Performance Goals**: the real flow under 60 s; per-reply bound 20 s; exit bound 15 s
**Constraints**: offline (no provider, no network); stops only processes it started; no product source change
**Scale/Scope**: 1 test source, 1 CMake block, 1 TSV row

## Constitution Check

- I Native toolchains: C++ and CMake only; Windows of record, Linux and macOS through the same CMake. PASS
- II Local-first, offline: the test starts a local stdio program only; no provider, no socket. PASS
- III Modular, safe integrations: the stdio server's grants are exercised as shipped (`--grant-propose`); no new grant. PASS
- IV Verified MIDI correctness: not touched. N/A
- V Proportionate, honest verification: the checker is shown to fail on five planted modes and pass on the faithful
  relay; judged by exit code (QTest), not by a printed line. PASS
- VI Honest claims: the table names only a registered test (`docs.user_flows`). PASS
- VII Provenance, privacy, license: no data leaves the machine; MIT unchanged. PASS
- Qt-free core: no mg_core change; the test lives in the Qt runner only. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3839-mg-3839-mg-2199-stdio-tool-server-flow/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/flow-checker.md
└── tasks.md
```

### Source Code (repository root)

```text
tests/mcp/ws_stdio_flow_test.cpp      # new: workspace fixture, flow checker, real + relay + planted runs
tests/mcp/CMakeLists.txt              # new block: mg_test_program(mg_qt_tests ...), add_test mcp.ws_stdio_flow
tests/docs/user_flows/user-flows.tsv  # W7-106 covered, names mcp.ws_stdio_flow
```

**Structure Decision**: the test sits in tests/mcp beside the other MCP stdio tests, registered inside
`if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws_mcp)` so the Qt-free core build never sees it.

## Complexity Tracking

None.
