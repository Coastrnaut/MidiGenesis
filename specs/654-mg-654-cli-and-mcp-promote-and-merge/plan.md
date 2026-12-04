# Implementation Plan: CLI and MCP promote and merge

**Branch**: `feat/mg-654-cli-mcp-promote-merge` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/654-mg-654-cli-and-mcp-promote-and-merge/spec.md` (MG-654, R6-025).

## Summary

Script draft-branch promotion and merge from `midigenesis_ws` and MCP as an explicit user action with the same checks
as the GUI (locks, stale revision refusal, conflict report). No new mutable store: the new `midigenesis_ws merge` and
`midigenesis_ws promote` handlers in src/cli_ws/ and the new MCP song-workspace tools `song.merge` and `song.promote`
(src/mcp/song_workspace_tools.cpp) call the existing workspace service functions the studio calls
(`ws::stageMerge` + `ws::commitMerge`, `ws::stagePromotion` + `ws::commitPromotion`, through a `ws::DocumentBridge`
attached to the target branch, guarded by `ws::requireOrigin`). The Qt dependency stays in the `midigenesis_ws` host and
`mg_workspace_qt`; mg_core is unchanged. Tests script promotion and merge on fixture workspaces (clean, stale revision,
locked region, both-changed conflict, wrong hash, missing flags) and compare the stored version with the studio path on
an identical fixture copy.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Python 3 (`python -I`) only for evidence tooling.

**Primary Dependencies**: mg_core workspace module (selective_merge, candidate_promotion, document_bridge,
branch_switch, service); mg_workspace_qt (SQLite store and project lock) for `midigenesis_ws`; mg_mcp (Qt-free) for the
MCP tools; Qt 6 Test for the CLI test.

**Storage**: the existing song workspace (SQLite store via mg_workspace_qt for the CLI; MemoryWorkspaceStore or the
same SQLite store for MCP). No new table, no new store.

**Testing**: `cli.r6_ws_promote_merge` (Qt test program in mg_qt_tests, in-process `mg::wscli::run` on real workspace
directories, plus the studio path on identical copies); `mcp.r6_promote_merge` (Qt-free check program in mg_core_tests,
in-process `McpServer` over MemoryWorkspaceStore fixtures).

**Target Platform**: Windows x64 (windows-msvc-release; core preset for the Qt-free check).

**Project Type**: desktop application with command-line and MCP front ends.

**Performance Goals**: a merge or promotion on the fixtures completes in well under one second; no new performance
target (existing service limits apply).

**Constraints**: offline, zero outbound connections, 0 USD; Qt-free mg_core and mg_mcp; no new exit code; no
credentials or paths in tool arguments; closed MCP input schemas.

**Scale/Scope**: two CLI verbs, two MCP tools, one host flag, two test programs, doc updates in
docs/guides/workspace-cli.md and docs/guides/developer-architecture.md.

## Constitution Check

- I. Native Windows toolchain: MSVC + CMake presets only. PASS.
- II. Local-first, offline, deterministic core: no network, no provider; mg_core untouched; mg_mcp stays Qt-free. PASS.
- III. Modular engines and safe optional integrations: MCP merge only behind an explicit launch grant naming the branch;
  default listing unchanged. PASS.
- IV. Verified MIDI correctness: no MIDI change. N/A.
- V. Test-first: named tests are written before the handlers and fail first (missing verb / unknown tool). PASS.
- VI. Honest claims: the equivalence claim is tested on fixtures field by field; no listening claim. PASS.
- VII. Provenance and privacy: versions are recorded as the person with merge/promote decisions; no transcripts,
  credentials or paths in evidence. PASS.
- Studio 2.0 durable composition and human control: single workspace service, atomic compare-and-commit, lock checks,
  stale refusal, explicit user promotion only. PASS.

## Design

### Command line (`src/cli_ws/ws_cli.cpp`)

- `midigenesis_ws merge DIR --from SOURCE --into TARGET [--base TOKEN --apply] [--min-free-mb N] [--json]`
- `midigenesis_ws promote DIR --candidate REV --hash HASH --into TARGET [--base TOKEN --apply] [--min-free-mb N] [--json]`
- Preview (no `--apply`): `openReadOnly`, `WorkspaceService::open`, stage, print the report (contract
  [contracts/cli-promote-merge.md](contracts/cli-promote-merge.md)); exit 0 with a clean or conflicting stage, writes
  nothing.
- Apply: `openForWrite` (project lock, `ws.cli.in_use` exit 7), `guardedStore` health guard, service open, stage,
  `DocumentBridge::attach(service, TARGET)`, `requireOrigin(bridge head branch, staged target)`, then the staged token is
  replaced by `--base` so the single service compare-and-commit refuses a stale target (`ws.service.stale`) exactly as
  for a moved studio head; conflicts refuse with `ws.merge.conflicts` before any write (commitMerge/commitPromotion);
  locked material is a `locked` conflict at staging and is refused again by the service (`ws.service.locked`).
- Labels equal the studio's: merge `Merge from <SOURCE>`, promotion `promote candidate`.
- Exit codes through `exitCodeFor`, extended with mappings only: `ws.merge.conflicts`, `ws.merge.nothing`,
  `ws.merge.locked`, `ws.promote.hash`, `ws.promote.candidate`, `ws.bridge.branch` -> 7; `ws.merge.unknown`,
  `ws.merge.scope`, `ws.bridge.token` -> 2; `ws.merge.no_ancestor`, `ws.merge.track` -> 5.

### MCP (`src/mcp/song_workspace_tools.cpp`, `include/midigenesis/mcp/song_workspace.h`)

- New `registerSongMergeTools(ToolRegistry&)` registers `song.merge` and `song.promote` (side effect
  project_mutation, capability `project.mutate`). Hosts call it only when the person granted a merge target, so the
  default tool listing (and the existing "no merge tool listed" check) is unchanged.
- `ServerOptions::songMergeTarget` / `ToolContext::songMergeTarget` (`std::optional<std::string>`) carry the granted
  target branch; a call naming another `into` is refused with `mcp.song.merge_target`. Without the capability the
  server's permission policy denies the call (`mcp.permission.denied`).
- The tools stage and commit through the same functions as the CLI; the commit is the person's (DocumentBridge,
  Actor::user()) because the person named the branch at launch; labels `Merge from <from> (MCP, launch grant)` and
  `promote candidate (MCP, launch grant)`.
- Contract: [contracts/mcp-promote-merge.md](contracts/mcp-promote-merge.md).

### MCP host (`src/cli_ws/mcp_main.cpp`)

- `--grant-merge BRANCH` (1..128 bytes, branch-name pattern): opens the workspace as writer (as `--grant-propose`),
  `options.permissions.grant("project.mutate")`, `options.songMergeTarget = BRANCH`, `registerSongMergeTools`.

### Files

- src/cli_ws/ws_cli.cpp (verbs, usage, exit mapping), src/cli_ws/mcp_main.cpp (flag)
- src/mcp/song_workspace_tools.cpp, include/midigenesis/mcp/song_workspace.h, include/midigenesis/mcp/server.h,
  include/midigenesis/mcp/tool_registry.h, src/mcp/server.cpp (context field)
- tests/workspace_qt/test_r6_ws_promote_merge.cpp, tests/core_standalone/r6_mcp_promote_merge_check.cpp,
  tests/r6_promote_merge.cmake (included from tests/CMakeLists.txt)
- docs/guides/workspace-cli.md, docs/guides/developer-architecture.md

### Data and fixtures

Workspace fixtures built by the tests (deterministic scores, no external data): main with versions, a draft branch
`idea` changing notes main did not change (clean), a both-changed note (conflict), a locked chorus section changed on
the draft (locked region), an assistant candidate on a draft branch (promotion), and a main edit after the preview
(stale). Each fixture is built twice from the same seed; the CLI runs on copy A and the studio path on copy B.

### Evidence

`.autonomy/evidence/MG-654/`: the named-test logs, a CLI transcript (preview, apply, stale refusal, conflict refusal on
a fixture workspace through the real `midigenesis_ws`), a manifest with command, exit code, log sha256 and revision.

## Assumptions

- The GUI path is `StudioDocument::commitMerge` / `acceptPromotion`, which call `ws::stageMerge`/`ws::commitMerge` and
  `ws::stagePromotion`/`ws::commitPromotion` on a DocumentBridge of the active (target) branch; the test calls these
  functions directly on the identical copy (no widgets), since StudioDocument adds only pending-gesture flushing and UI
  signals.
- Compared fields: envelope (content) hash, score hash, change kind (operation), parent count, second parent, decision
  kind; ids and timestamps differ by design.
- The stale check is the service's: the apply commits against the token the person passes in `--base`.
- Conflict resolution stays in the studio (MG-385 dialog); scripts receive the report and the refusal.
- MCP merge commits are the person's because the grant is the person's explicit launch decision naming the branch; the
  grant is never implied by `--grant-propose`.
- `--from` accepts what `stageMerge` accepts (branch name or id, revision id, named version); scripts that need a fixed
  incoming version pass the revision id from the preview.

## Known issues

- LOW (analyze D1): constitution V asks for native Debug and core builds; by owner decisions (gates skip Debug,
  B6) the slot builds Release only and the lead's gate builds and tests windows-msvc-core-release; CI keeps Debug.
- LOW: conflict resolution is not scriptable here (report and refuse only); resolution stays in the studio (MG-385).
- LOW: when `--from` names a branch, its head at apply time is merged; scripts that need the previewed incoming
  version pass the revision id reported by the preview.

## Project Structure

### Documentation (this feature)

```text
specs/654-mg-654-cli-and-mcp-promote-and-merge/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   ├── cli-promote-merge.md
│   └── mcp-promote-merge.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/cli_ws/ws_cli.cpp, src/cli_ws/mcp_main.cpp
src/mcp/song_workspace_tools.cpp, src/mcp/server.cpp
include/midigenesis/mcp/song_workspace.h, server.h, tool_registry.h
tests/workspace_qt/test_r6_ws_promote_merge.cpp
tests/core_standalone/r6_mcp_promote_merge_check.cpp
tests/r6_promote_merge.cmake
```

**Structure Decision**: existing single-repository layout; no new module.

## Complexity Tracking

No constitution violation to justify.
