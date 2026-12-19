# Implementation Plan: MG-2057 The MCP score reader reads draft branches through the shared handler

**Branch**: `feat/g019-evaluation` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2057-mg-2057-evaluation-metric-catalog-and-calibration-system-par-20/spec.md`

## Summary

MCP `song.read` today asks the song workspace service for a branch snapshot directly, while the command-line song route
reads through the shared workspace command `snapshot.read` (MG-322 contract). The change routes `song.read` through that
shared command (as `song.info` and `song.history` already do), builds its answer from the command's result, and adds the
Qt-free test `mcp.score_reader_draft`, which reads a draft branch on both routes and compares them.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang presets)
**Primary Dependencies**: mg_core (workspace service, shared command contract), mg_mcp (McpServer, song tools); no Qt
**Storage**: in-memory workspace store in the test; the bound song workspace in the product
**Testing**: CTest, one standalone check program registered in `tests/workspace_bridges.cmake` next to the MG-331 check
**Target Platform**: Windows x64 (record), Linux and macOS (development)
**Project Type**: desktop app plus CLI plus MCP server; this change is in the MCP server library
**Performance Goals**: one extra score round trip through canonical JSON per read (bounded by the 1 MiB score limit); no target change
**Constraints**: read only; offline; Qt-free; output fields and schema of `song.read` unchanged; no new tool or grant
**Scale/Scope**: one tool handler (`src/mcp/tools/song_workspace_tools.cpp`), one test program, one CMake registration

## Constitution Check

- I Native toolchains: C++/CMake only. Pass.
- II Local-first, offline, deterministic core: read only, no network; mg_core stays Qt-free. Pass.
- III Modular engines and safe integrations: MCP stays propose-only; reads need only `score.read`. Pass.
- IV Verified MIDI correctness: no MIDI or score content change. Pass.
- V Proportionate verification: one targeted test plus the existing MG-331 check. Pass.
- VI Honest quality claims: no metric, CHART or quality claim touched. Pass.
- VII Provenance and privacy: no new data leaves the process; no credentials. Pass.
- Studio 2.0: the single song workspace service stays the one source; reads never write. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/2057-mg-2057-evaluation-metric-catalog-and-calibration-system-par-20/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/song-read-draft.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/mcp/tools/song_workspace_tools.cpp        # song.read through the shared snapshot.read command
tests/core_standalone/mcp_score_reader_draft_check.cpp   # new check (mcp.score_reader_draft)
tests/workspace_bridges.cmake                 # registers the check
```

**Structure Decision**: change the existing MCP song tool in place; the new test sits beside the MG-331 song-workspace
check and links mg_mcp the same way.

## Complexity Tracking

None.
