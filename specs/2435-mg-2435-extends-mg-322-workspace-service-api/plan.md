# Implementation Plan: Workspace service API residual checks (MG-2435)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Test-first. Four new test programs; no product change is planned. If a check fails on current code, the build agent makes the
smallest fix in the named file and records it in tasks.md and the commit (rule: product fix only on a finding).

| Part | Program (new) | Store | Registered in |
|---|---|---|---|
| AC-1 checkpoint restore, `/tmp` seam row | tests/core_standalone/workspace_service_residual_check.cpp, mode `restore` | MemoryWorkspaceStore | tests/workspace/CMakeLists.txt after core.workspace_service_standalone (~52) |
| AC-1 CLI/studio parity | tests/cli/studio/reports/workspace_parity_check.cpp | in-memory `Song` (reports_common.h) | tests/cli/studio/reports/reports.cmake (`mg_reports_program`, `mg_reports_test`) |
| AC-1 copied folder, path spellings, link refusal | tests/qt/workspace_copy_path_check.cpp | SqliteWorkspaceStore | tests/qt/CMakeLists.txt `mg_add_backlog_qtest`, linking mg_workspace_qt |
| AC-2 stale, locks, immutable snapshots | workspace_service_residual_check.cpp, mode `refusals` | MemoryWorkspaceStore | as above |
| AC-3 dispatcher order | tests/core_standalone/shell_refusal_order_check.cpp | none | tests/shell.cmake after core.shell_presentation (~9) |

Design per part:

- **Checkpoint restore**: commit c1, `checkpoint("main", Manual, nullopt, ...)` → record; commit c2, c3; `restore("main", head
  token, record.revision, ChangeKind::Restore, ...)`; head score bytes (canonical envelope score bytes) equal c1's; history
  length grows by one; restoring again at the head is accepted as one more version with the same content (ruling 608).
- **`/tmp` row**: `mg::platform::noFollowOpenPath` (include/midigenesis/core/platform.h:89) on "/tmp/x": on macOS gives
  "/private/tmp/x" with no refused link; elsewhere gives the input unchanged.
- **Parity**: two equal `Song`s, the same proposal recorded with the helpers of studio_proposal_records.h (as
  stale_parts_check.cpp does). Song A: `studio proposals accept ID --base HEAD`. Song B: `ws::stagePromotion(service, "main",
  ID, hash)` then `ws::commitPromotion(bridge, staged, label)` (candidate_promotion.h:53,58), the calls
  StudioDocument::stagePromotion/acceptPromotion make (src/gui/document.cpp ~923-945). Compare head score bytes and revision
  kind. Part selection: `orch::previewSelection` + `orch::acceptSelection` over all bars of the candidate on song C, compared
  with song B: same score bytes.
- **Copy and path** (Qt): create a song in a temp folder, commit, close; `std::filesystem::copy` recursive to a second folder;
  open the copy: same workspace id and head; commit to the copy; reopen the original: head unchanged. Path spellings: open via
  a relative path and via a trailing separator: same workspace id and head. Link: create a directory symlink to the parent
  (skip that row with a printed note where creating links is not permitted, e.g. Windows without the privilege) and open
  through it: ws.store.permission naming the link (sqlite_store.cpp:57-64).
- **Stale**: replace the either/or of workspace_service_check.cpp:127 with a new exact check in the new program (the gated
  test is not edited): a token one revision behind gives exactly ws.service.stale on commit and on stage.
- **Locks**: lock a note; commit, commitSequence (two requests, the second touches the lock: whole sequence refused, head
  unchanged) and restore to a revision where the locked note differs: each exactly ws.service.locked, revision count unchanged.
  createBranch, createBranchFromVersion and checkpoint are not refused for the lock.
- **Immutable snapshot**: take a snapshot; commit through each binding of workspace/commands.h (cli, gui, mcp, as the MG-322
  check does); the earlier snapshot's score bytes, token and revision id are unchanged.
- **Dispatcher**: build a `CommandDispatcher` (shell/commands.h) and set up each pair of the five reasons (unknown: unknown
  name; disabled: the command's enabled predicate false; no_song: nothing published; read_only: a read-only publication;
  stale: an outdated revision argument). For each of the 10 pairs plus all five together, from each of the five
  `CommandSource` values, the code is the earlier one and the handler counter stays 0. A pair that cannot be set up together
  (unknown with any reason that needs a known command) is set up by using the unknown name with the others' state present.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (workspace service, shell dispatcher, platform seam), mg_studio_cli (in-process studio commands), mg_workspace_qt (SQLite store, Qt test only)

**Storage**: in memory; temporary SQLite folders for the Qt test

**Testing**: `^backlog\.r8_162\.`; reruns `^core\.workspace_service_standalone$`, `^core\.shell_presentation$`, `^test_workspace_sqlite$`

**Target Platform**: Windows x64 record; Linux, macOS (the `/tmp` row is live only on macOS)

**Project Type**: library tests

**Performance Goals**: each test under 60 s

**Constraints**: mg_core tests stay Qt-free; no gated test edited; no schema change; offline

**Scale/Scope**: 4 new test sources, 4 CMake edits

## Constitution Check

- Single durable workspace service; compare-and-commit, locks and stale refusal are what is checked. PASS.
- Qt-free core: the core programs link mg_core only; only the copy/path test links Qt. PASS.
- Stored projects replay unchanged: no stored field changes. PASS.
- Offline, no provider. PASS.

Re-check after design: PASS.

## Project Structure

```text
tests/core_standalone/workspace_service_residual_check.cpp
tests/core_standalone/shell_refusal_order_check.cpp
tests/cli/studio/reports/workspace_parity_check.cpp
tests/qt/workspace_copy_path_check.cpp
tests/workspace/CMakeLists.txt, tests/shell.cmake, tests/cli/studio/reports/reports.cmake, tests/qt/CMakeLists.txt
```

## Complexity Tracking

None.
