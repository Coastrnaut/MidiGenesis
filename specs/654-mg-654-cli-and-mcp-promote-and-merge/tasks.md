# Tasks: CLI and MCP promote and merge (MG-654, R6-025)

**Input**: Design documents from `specs/654-mg-654-cli-and-mcp-promote-and-merge/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md
**Tests**: required (test-first). Named tests: `cli.r6_ws_promote_merge`, `mcp.r6_promote_merge`.

## Phase 1: Setup

- [X] T001 Register the two named tests in tests/r6_promote_merge.cmake (Qt test program `r6_ws_promote_merge` in mg_qt_tests as `cli.r6_ws_promote_merge` with MG_WS_MCP_EXE pointing at midigenesis_ws_mcp, Qt PATH/plugin environment, RUN_SERIAL; Qt-free check program `r6_mcp_promote_merge_check` in mg_core_tests linking mg_mcp as `mcp.r6_promote_merge`) and include it from tests/CMakeLists.txt; re-run `cmake --preset windows-msvc`

## Phase 2: Foundational

- [X] T002 Add the merge-target context: `std::optional<std::string> songMergeTarget` in include/midigenesis/mcp/server.h (ServerOptions) and include/midigenesis/mcp/tool_registry.h (ToolContext), copied in src/mcp/server.cpp next to songWorkspace
- [X] T003 Extend `exitCodeFor` in src/cli_ws/ws_cli.cpp with mappings only (no new exit code): ws.merge.conflicts, ws.merge.nothing, ws.merge.locked, ws.promote.hash, ws.promote.candidate, ws.bridge.branch -> 7; ws.merge.unknown, ws.merge.scope, ws.bridge.token -> 2; ws.merge.no_ancestor, ws.merge.track -> 5

## Phase 3: User Story 1 - Merge from the command line (P1)

**Goal**: `midigenesis_ws merge` preview and apply equal to the studio merge path.
**Independent test**: `cli.r6_ws_promote_merge` merge cases.

- [X] T004 [US1] Write the failing merge cases in tests/workspace_qt/test_r6_ws_promote_merge.cpp: fixture builder (main with versions, draft `idea` changing other notes; identical copies A and B), preview writes nothing (SHA-256 of workspace.sqlite before = after, exit 0, empty conflicts, target token reported), apply on A vs `ws::stageMerge`+`ws::commitMerge` through a DocumentBridge on B with label `Merge from idea` (equal envelope hash, score hash, operation merge, parent count 2, second parent = incoming revision, decision merge), stale `--base` exit 7 `ws.service.stale` with main head unchanged, locked chorus section changed on the draft (preview conflict reason `locked`, apply exit 7 `ws.merge.conflicts`, head unchanged), both-changed note (exit 7 `ws.merge.conflicts`, conflict reason `both_changed`), missing `--into` / `--apply` without `--base` exit 2, already-contained source exit 7 `ws.merge.nothing`, unknown source exit 2 `ws.merge.unknown`, malformed `--base` exit 2, apply while another handle holds the project lock exit 7 `ws.cli.in_use` with nothing written
- [X] T005 [US1] Implement `cmdMerge` in src/cli_ws/ws_cli.cpp: parse `--from`, `--into` (required), `--base`, `--apply`, `--min-free-mb`, `--json`; preview via openReadOnly + stageMerge; apply via openForWrite + guardedStore + stageMerge + DocumentBridge::attach(TARGET) + requireOrigin + staged.currentToken = `--base` + commitMerge(label `Merge from <SOURCE>`); report per data-model.md (`mg.ws.merge/1`) in JSON and text; add the usage lines and dispatch in `run`
- [X] T006 [US1] Build windows-msvc-release and run `cli.r6_ws_promote_merge` until the merge cases pass

## Phase 4: User Story 2 - Promote from the command line (P1)

**Goal**: `midigenesis_ws promote` equal to the studio promotion path.
**Independent test**: `cli.r6_ws_promote_merge` promote cases.

- [X] T007 [US2] Add the failing promote cases to tests/workspace_qt/test_r6_ws_promote_merge.cpp: assistant candidate on a draft branch (identical copies), preview writes nothing, apply on A vs `ws::stagePromotion`+`ws::commitPromotion` on B with label `promote candidate` (six fields equal, decision promote), wrong hash exit 7 `ws.promote.hash`, a person's version as candidate exit 7 `ws.promote.candidate`, stale `--base` exit 7 `ws.service.stale`, missing `--hash` exit 2; nothing written on each refusal
- [X] T008 [US2] Implement `cmdPromote` in src/cli_ws/ws_cli.cpp sharing the merge report/apply helpers: `--candidate`, `--hash` (pattern `^[0-9a-f]{64}$`), `--into` required; stagePromotion; commitPromotion with label `promote candidate`; candidate {revision, hash, author} in the report
- [X] T009 [US2] Build and run `cli.r6_ws_promote_merge` until all CLI cases pass

## Phase 5: User Story 3 - MCP song.merge and song.promote under a launch grant (P2)

**Goal**: MCP tools with the same checks and results, only under `--grant-merge BRANCH`.
**Independent test**: `mcp.r6_promote_merge` (and the host flag case in `cli.r6_ws_promote_merge`).

- [X] T010 [P] [US3] Write the failing check tests/core_standalone/r6_mcp_promote_merge_check.cpp (MemoryWorkspaceStore fixtures): without grant the tools are not listed by the default registration and, when registered without `project.mutate`, a call is denied `mcp.permission.denied` with head unchanged; with grant `main`: preview writes nothing, clean merge applied equals the library path on an identical fixture (six fields), other `into` refused `mcp.song.merge_target`, apply without base `mcp.song.base_required`, stale token `ws.service.stale`, conflicting/locked change `ws.merge.conflicts` with conflicts listed, promote applied equals the library path, wrong hash `ws.promote.hash`, unknown input field refused by the closed schema; every refusal leaves the head unchanged
- [X] T011 [US3] Add the host-flag case to tests/workspace_qt/test_r6_ws_promote_merge.cpp: `midigenesis_ws_mcp --workspace W` lists no merge tool; `--grant-merge main` lists `song.merge` and `song.promote` and a scripted preview call answers; an invalid branch value exits 2
- [X] T012 [US3] Implement `registerSongMergeTools` in src/mcp/song_workspace_tools.cpp and declare it in include/midigenesis/mcp/song_workspace.h: `song.merge` (from, into, base_revision, apply) and `song.promote` (candidate_revision, candidate_hash, into, base_revision, apply), closed schemas, side effect project_mutation with capability project.mutate, target check against ctx.songMergeTarget, commits through DocumentBridge (person) with labels `Merge from <from> (MCP, launch grant)` / `promote candidate (MCP, launch grant)`; update the header comments that said no MCP tool merges
- [X] T013 [US3] Add `--grant-merge BRANCH` to src/cli_ws/mcp_main.cpp (writer open, permissions.grant("project.mutate"), songMergeTarget, registerSongMergeTools, usage text)
- [X] T014 [US3] Build and run both named tests until they pass

## Phase 6: Polish and evidence

- [X] T015 [P] Update docs/guides/workspace-cli.md (merge/promote verbs, exit codes, `--grant-merge`) and docs/guides/developer-architecture.md (MCP merge only under the launch grant)
- [X] T016 Merge main (commit at once), re-run `cmake --preset windows-msvc`, build windows-msvc-release (below normal, -j 8)
- [X] T017 Test-count check: `ctest --preset windows-msvc-release -N -R "^(cli\.r6_ws_promote_merge|mcp\.r6_promote_merge)"` reports Total Tests: 2; run them with `R6RX='^^(cli\.r6_ws_promote_merge^|mcp\.r6_promote_merge)'`
- [X] T018 Core-release build and tests: skipped in the slot (lead override B6; the gate builds and tests windows-msvc-core-release)
- [X] T019 Full Release ctest (`ctest --preset windows-msvc-release -j 8`, below normal); rerun load-related timeouts alone; record both counts
- [X] T020 Write evidence under .autonomy/evidence/MG-654/: named-test log, full-suite log, CLI transcript (preview, apply, stale and conflict refusals through the real midigenesis_ws on a fixture), manifest.json (command, exit code, log sha256, revision); no credentials
- [X] T021 Checklist count: `grep -c "\- \[ \]" specs/654-mg-654-cli-and-mcp-promote-and-merge/checklists/*.md` prints 0 for each file
- [X] T022 Final report (P9) to the lead

## Dependencies

- T001 -> T004/T010; T002 -> T012; T003 -> T005.
- US1 (T004-T006) -> US2 (T007-T009) share the test file and handler helpers (sequential).
- US3 depends on T002; T010 [P] can be written in parallel with US1/US2 (different file).
- Polish after all stories.

## Parallel example

- T010 (tests/core_standalone/r6_mcp_promote_merge_check.cpp) alongside T004 (tests/workspace_qt/...).
- T015 docs alongside T016 build.

## Implementation strategy

MVP = US1 (scripted merge with stale/conflict refusal); then US2 (promotion); then US3 (MCP under grant). Each story
is verified by its cases in the named tests before the next starts.
