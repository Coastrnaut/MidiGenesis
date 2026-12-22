# Implementation Plan: Role tools read the draft they are bound to, and say which revision they read

**Branch**: `feat/r7-g134-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: `specs/1955-mg-1955-mcp-and-role-tools-system-interact-part-2/spec.md` (MG-1955, AC-2)

## Summary

`mcp::buildRoleClientTools` gains an optional `RoleToolBinding` (bound branch, default "main"). One helper,
`mcp::boundSongVersion(song, branch)`, reads the bound head once and returns the branch, the revision id, the revision
token and an `orch::Snapshot` copy; the core song tools take the copy and the registry song tools (`song.read`,
`song.history`) get the bound branch set in their input by the bridge. A second helper, `mcp::withReadNote`, adds the
`read_from` member to every successful song-reading result under a draft binding. The guard watches the bound branch.
`RoleToolRun` records `boundBranch` and `readRevision`. Under a draft binding the main-only song-bound tools are not
offered and song-reading or propose tools declare `draft_branch` in their identity. Test `mcp.role_tools_draft_snapshot`
(a `mg_core_tests` program linking mg_mcp) builds a planted workspace with main and a differing draft.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_mcp (tool service, Qt-free), mg_core (workspace service, orchestration)
**Storage**: in-memory workspace store in the test; no stored format changes
**Testing**: CTest, `mg_core_tests` program `role_tools_draft_snapshot_check`
**Target Platform**: Windows x64 (record), Linux/macOS dev
**Project Type**: desktop app + Qt-free tool service
**Performance Goals**: one extra branch read per bind; none per call
**Constraints**: default binding byte-identical (FR-009); read/analyse/propose only, <= 20 per role; opaque ids; no
provider call; no CLI flag, MCP tool or schema literal added
**Scale/Scope**: 2 source files, 1 check program

## Constitution Check

- II Local-first deterministic core: Qt-free tool service; planted workspace; no network. PASS
- III Safe integrations: no new tool class; propose still writes only a new draft branch. PASS
- V Honest verification: two planted reverts (core route, registry route) must be caught. PASS
- VII Privacy: the read note holds an opaque revision id and a branch name only; MG-1227 scope rules unchanged. PASS
- Studio 2.0 single workspace service: reads go through `WorkspaceService::snapshot`; no competing score. PASS

Post-design re-check: PASS.

## Project Structure

```text
specs/1955-mg-1955-mcp-and-role-tools-system-interact-part-2/  plan, research, data-model, quickstart, contracts/
include/midigenesis/mcp/role_tools.h      # RoleToolBinding, BoundSongVersion, boundSongVersion, withReadNote, RoleToolRun fields
src/mcp/tools/role_tools.cpp              # binding, shared helpers, guard, identity, offered set
tests/core_standalone/role_tools_draft_snapshot_check.cpp  # new check program
tests/core/CMakeLists.txt                 # registers mcp.role_tools_draft_snapshot
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # row if the core filter drops it
```

**Structure Decision**: existing layout; the helpers sit with the bridge that owns role tool binding.

## Complexity Tracking

None.
