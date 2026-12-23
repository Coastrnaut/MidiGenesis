# Implementation Plan: MCP tools give names and chart text only cleaned and with the right to read (MG-4328)

**Branch**: `spec/next-consent` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4328-mg-4328-mcp-names-and-chart-text-cleaned/spec.md`

## Summary

The two chart tools need `score.read` when they are given a stored song. All open places for names use the existing rule. Chart text goes out cleaned
with its comments, says which lines were changed, and can't come back into the song with a placeholder.

## Technical Context

**Language/Version**: C++20, no Qt in the tools

**Primary Dependencies**: none added

**Storage**: none changed

**Testing**: `tests/core_standalone/mcp_sent_names_check.cpp` as model; new `tests/core_standalone/mg4328_mcp_cleaned_check.cpp`; both real servers in
`tests/mcp/ws_stdio_flow_test.cpp` and `tests/scripts/mcp_end_to_end.cpp`; named tests `backlog.mg_4328.*`

**Target Platform**: Windows x64 is of record; Linux and macOS share the code

**Project Type**: two servers beside the desktop program

**Performance Goals**: within the time limit of a call (10 s) for the longest chart text

**Constraints**: plain songs get the same bytes; role texts and command line stay

**Scale/Scope**: two rights, ten answers, one page, the tool catalog

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- II, offline and Qt-free core. PASS
- III, local assistants get only what they are allowed: stricter. PASS
- V, honest verification: real servers, no provider. PASS
- VII, privacy: this feature. PASS
- Public interface: a call that worked with `mgl.read` alone now needs `score.read`. Both servers grant it at the start, so only a host with its own
  narrower rights notices. Named in the page. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4328-mg-4328-mcp-names-and-chart-text-cleaned/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/cleaned-answers.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mcp/tool_registry.h, src/mcp/tool_registry.cpp, src/mcp/protocol/server.cpp, src/mcp/catalog.cpp   the second list of rights
src/mcp/tools/mgl_tools.cpp                        the two chart tools
src/orchestration/song_tools.cpp                   chart text cleaned with comments
src/orchestration/chart_patch.cpp                  the words of the refusal
src/mcp/tools/workspace_tools.cpp, edit_tools.cpp, inspection_tools.cpp, song_workspace_tools.cpp   names
src/mcp/tools/role_tools.cpp, src/mcp/cli_parity.cpp   role text kept; difference to the command line named
docs/mcp/README.md, docs/guides/privacy-security.md, the generated tool catalog
```

**Structure Decision**: cleaning in the tools, not in one filter behind them. A filter couldn't tell a name from a whole content that has to stay.

**Order**: after MG-4297 (same search). Beside MG-4322 (`song.read`) in the same file.

## Complexity Tracking

None.
