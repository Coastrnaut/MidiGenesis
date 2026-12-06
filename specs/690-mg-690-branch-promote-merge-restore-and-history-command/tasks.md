# Tasks: Branch, promote, merge, restore and history commands (MG-690, R6-068)

**Input**: Design documents from `specs/690-mg-690-branch-promote-merge-restore-and-history-command/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/studio-branch.md, quickstart.md

**Tests**: required (test-first). Named tests: `core.r6_studio_branch`, `cli.r6_studio_branch`. Each test task is
written before the implementation it guards and fails (missing commands, exit 2 `studio.usage.unknown_command`) until
that implementation lands. Existing suites stay green: `cli.r6_ws_promote_merge`, `mcp.r6_promote_merge`,
`core.r6_studio_*`, `cli.r6_studio_*`, `governance.r6_studio_catalog_*`.

## Phase 1: Setup

- [X] T001 Register the two named tests (sources may start as failing stubs): `core.r6_studio_branch` in tests/core/CMakeLists.txt (program `r6_studio_branch_check`, source tests/cli/studio/branch/studio_branch_core_check.cpp, links mg_studio_cli mg_core, PASS_REGULAR_EXPRESSION "r6_studio_branch_check: OK") and `cli.r6_studio_branch` in tests/cli/CMakeLists.txt (Qt test program `r6_studio_branch` from tests/cli/studio/branch/test_r6_studio_branch.cpp, links mg_core mg_ws_cli Qt6::Test Qt6::Core, MG_WS_EXE define, RUN_SERIAL, TIMEOUT 600, offscreen environment, transcript path argument)

## Phase 2: Foundational (blocking prerequisites)

- [X] T002 Write the shared fixture builders used by both tests (Clean, Conflict, Locked, LockedSection, Candidate, History; seeded IdGenerator for the in-memory copies) inside tests/cli/studio/branch/studio_branch_core_check.cpp and tests/cli/studio/branch/test_r6_studio_branch.cpp
- [X] T003 Add the shared merge-and-promote action `ws::runMergeAction` (request: operation merge|promote, target, source, candidate, candidate hash, apply, base token, label; outcome: report, error, committed) in include/midigenesis/workspace/merge_action.h and src/workspace/merge_action.cpp (mg_core, Qt-free, report JSON identical to R6-025's)
- [X] T004 Move `midigenesis_ws merge|promote` onto `ws::runMergeAction` in src/cli_ws/ws_cli.cpp (pre-checks, locking, labels and output framing unchanged)
- [X] T005 Move MCP `song.merge|song.promote` onto `ws::runMergeAction` in src/mcp/song_workspace_tools.cpp (grant and base checks unchanged)
- [X] T006 Studio core: `Invocation::baseRevision` and `Invocation::errorResult` (trailing members), `promote` flag, option forwarding line, `result` emitted beside `error` when `errorResult` is set, `addBranchCommands` declaration, in src/cli/studio_core.h and src/cli/studio_core.cpp; call `addBranchCommands(r)` from src/cli/studio_commands.cpp
- [X] T007 Exact exit mappings (no new code) in `exitCodeFor` in src/cli/studio_core.cpp: `ws.restore.unknown`, `ws.switch.unknown`, `ws.search.query`, `ws.diff.unknown`, `ws.version.unknown` -> 2; `ws.restore.nothing`, `ws.switch.archived` -> 7
- [X] T008 Re-run `cmake --preset windows-msvc-ninja` (new source files), build Release, confirm `cli.r6_ws_promote_merge` and `mcp.r6_promote_merge` pass after T003-T005

## Phase 3: User Story 1 - Merge and promote (P1) MVP

**Goal**: `studio branch merge|promote` with explicit promotion, base revision, conflict report and the shared action.
**Independent test**: same stored facts as `midigenesis_ws merge|promote` and the studio path on identical copies.

- [X] T009 [P] [US1] core test cases in tests/cli/studio/branch/studio_branch_core_check.cpp: clean merge equals studio path (envelope hash, score hash, operation, parents, second parent, decision); candidate promote equals studio promotion path; promote without `--promote` / without `--branch` -> 2 and heads unchanged; conflict and locked -> 7 `ws.merge.conflicts` with `result.conflicts` (kind, identity, reason) and heads unchanged, also with `--dry-run`; locked region -> 7 (`ws.merge.conflicts` with reason `locked`, or `ws.merge.locked`); stale base -> 7 `ws.service.stale`; no base without dry run -> 2 `studio.usage.base_revision`; clean dry run -> 0 and heads unchanged; wrong hash -> 7 `ws.promote.hash`; person's version -> 7 `ws.promote.candidate`
- [X] T010 [P] [US1] cli test cases in tests/cli/studio/branch/test_r6_studio_branch.cpp on persistent copies A/B/C: studio family vs `midigenesis_ws merge|promote --apply` vs studio path (equal facts); negative cases leave the database byte-identical; stale base exit 7 also through the real `midigenesis_ws` executable; transcript written
- [X] T011 [US1] Implement `branch merge` and `branch promote` handlers with catalog records in src/cli/studio_branch.cpp (requires `--branch`, `--promote` flag for promote, `--hash`, `--base-revision` unless dry run; candidate given as a branch name resolves to its head id; calls `ws::runMergeAction` with apply=true and the head token; conflict report via `errorResult`)

## Phase 4: User Story 2 - Restore and show (P1)

**Goal**: `studio revision restore|show`; restore appends one version equal to the target, never rewrites.
**Independent test**: restored version equals the studio restore path's; earlier versions intact.

- [X] T012 [P] [US2] core test cases: restore v1 on v1..v3 -> one new restore version with v1's content hash, equal to `ws::restoreVersion` on a copy, history keeps v1..v3 with unchanged hashes; equal content -> 7 `ws.restore.nothing`; stale base -> 7; unknown target -> 2 `ws.restore.unknown`; `revision show` fields and unknown id -> 2; restore with `--dry-run` -> 0 and heads unchanged (FR-010), in tests/cli/studio/branch/studio_branch_core_check.cpp
- [X] T013 [P] [US2] cli test case: persistent restore through the studio family vs studio path on copies, earlier versions intact, in tests/cli/studio/branch/test_r6_studio_branch.cpp
- [X] T014 [US2] Implement `revision restore` (DocumentBridge of `--branch`, `ws::restoreVersion`, reason default "restore <target>") and `revision show` (snapshotAt + revisionMetadata) with catalog records in src/cli/studio_branch.cpp

## Phase 5: User Story 3 - List, create, switch, diff (P2)

- [X] T015 [P] [US3] core test cases: create draft `idea` from main (head equals main head, other heads unchanged), duplicate name -> 2 `ws.service.name`, list fields, switch reports head/undo/pending and writes nothing, unknown -> 2 `ws.switch.unknown`, archived -> 7, diff counts equal `ws::diffVersions`, identical content empty; create with `--dry-run` -> 0 and no branch added (FR-010); list, switch, diff and show leave heads, sequence and event count unchanged (FR-008), in tests/cli/studio/branch/studio_branch_core_check.cpp
- [X] T016 [US3] Implement `branch list|create|switch|diff` with catalog records in src/cli/studio_branch.cpp

## Phase 6: User Story 4 - History list and search (P2)

- [X] T017 [P] [US4] core test cases: history list newest first with limit; search `--author agent` lists exactly the assistant versions; `--limit 1` returns `next` and `--before <next>` continues; history commands leave heads and event count unchanged (FR-008); invalid filter -> 2, in tests/cli/studio/branch/studio_branch_core_check.cpp
- [X] T018 [US4] Implement `history list|search` with catalog records in src/cli/studio_branch.cpp

## Phase 7: Polish & cross-cutting

- [X] T019 Regenerate docs/lab/reference/cli/command-catalog.md (`r6_studio_catalog_check docs docs/lab/reference/cli/command-catalog.md --write`) and update docs/cli/README.md command list if a docs check requires it
- [X] T020 Test-count check: `ctest --preset agent-ninja-release -N -R "^(core\.r6_studio_branch|cli\.r6_studio_branch)"` reports Total Tests: 2
- [X] T021 Run the named tests plus `cli.r6_ws_promote_merge`, `mcp.r6_promote_merge` and `^(core|cli|governance)\.r6_studio` in Release
- [X] T022 Merge main, rebuild, run the full Release ctest (`--timeout 900`)
- [X] T023 Write evidence under .autonomy/evidence/MG-690/ (commands, exit codes, log sha256, revision, the cli.r6_studio_branch transcript); core-release build/tests are run by the lead's gate (B6: agents never build the core presets)
- [X] T024 Checklist count 0 (`grep -c "\- \[ \]" specs/690-*/checklists/*.md`) and final report (P9)

## Dependencies

Setup (T001) -> Foundational (T002-T008) -> US1 (T009-T011) -> US2, US3, US4 (independent of each other, same handler
file so implemented in sequence) -> Polish. Tests of a story precede its implementation.

## Parallel opportunities

T009/T010 (different test files); T012/T013; T004/T005 (different files) after T003.

## Implementation strategy

MVP = US1 (merge and promote through the shared action). Then US2, US3, US4 in one handler file; catalog and docs last.
