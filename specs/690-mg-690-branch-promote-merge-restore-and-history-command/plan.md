# Implementation Plan: Branch, promote, merge, restore and history commands

**Branch**: `feat/mg-690-branch-commands` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/690-mg-690-branch-promote-merge-restore-and-history-command/spec.md`

## Summary

Ten studio commands (`branch list|create|switch|promote|merge|diff`, `revision restore|show`, `history list|search`)
join the R6-061 studio command family (`mg.studio.cli/1` envelope, one exit-code table, catalog). They are thin
handlers over the existing Qt-free workspace service API. Merge and promote run through ONE shared merge-and-promote
action in mg_core that `midigenesis_ws merge|promote` (R6-025) and the MCP tools `song.merge|song.promote` are moved
onto as well, so the three entry points cannot diverge (FR-006). Restore uses the studio's restore path
(`ws::restoreVersion` on a person's DocumentBridge). Promotion needs `--branch <target> --promote`; merge and promote
need `--base-revision` unless `--dry-run`; conflicts are reported in the envelope's `result` with exit 7 and nothing
is committed.

## Technical Context

**Language/Version**: C++20 (MSVC v143 14.44), CMake presets, Ninja + sccache for slot builds

**Primary Dependencies**: mg_core (workspace service, selective merge, candidate promotion, revision restore, branch
switch, version diff, history search), mg_studio_cli (R6-061 command core and MG-684 catalog), mg_mcp (song tools)

**Storage**: song workspace store (SQLite via the persistent `midigenesis_ws` studio host; MemoryWorkspaceStore for
`--input`, `midigenesis_studio_core` and the core test)

**Testing**: CTest; `core.r6_studio_branch` (Qt-free check program, mg_core_tests); `cli.r6_studio_branch` (Qt test
program driving `midigenesis_ws studio ...` in process via `mg::wscli::run` plus the real executable for the exit
codes, on persistent temporary project directories)

**Target Platform**: Windows x64 native

**Project Type**: CLI command family over a library

**Performance Goals**: each command on a fixture workspace finishes well under the test timeout (600 s per test)

**Constraints**: Qt-free command logic (mg_studio_cli links mg_core and mg_mcp only); offline, no provider; no new exit
code; no SQL in handlers; refusals write nothing

**Scale/Scope**: 10 commands, 1 shared mg_core action, 2 tests

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC/CMake presets only |
| II Local-first, offline, deterministic core | Pass: no provider or network; command logic Qt-free; `--seed/--clock` determinism of R6-061 kept |
| III Modular engines, safe integrations | Pass: no new integration; MCP behaviour unchanged except shared code path |
| IV Verified MIDI correctness | Not affected (no export change) |
| V Test-first, evidence-backed | Pass: named tests written before handlers; evidence under `.autonomy/evidence/MG-690/` |
| VI Honest quality | Pass: no musical quality claim |
| VII Provenance, privacy, license | Pass: promotion/merge/restore recorded as person decisions; no credentials, prompts or transcripts in output |
| Studio 2.0 durable composition | Pass: single workspace service, atomic validated commits, lock checks, stale refusal, explicit user promotion |

Post-design re-check: unchanged (Pass).

## Design

### Commands (contract: [contracts/studio-branch.md](contracts/studio-branch.md))

| Command | Side effect | Service call |
|---|---|---|
| `branch list` | read | `WorkspaceService::branches` + head sequence |
| `branch create --name N [--from REF] [--kind draft\|alternative]` | write | `createBranch` (or `createBranchFromVersion` for a named version) |
| `branch switch --branch B` | read | `resolveSwitchTarget` + `pendingWork` (switching is view state: nothing is written) |
| `branch diff --from A [--to B]` | read | `diffVersions` |
| `branch merge --branch T --from S [--base-revision R]` | write | shared action `ws::runMergeAction` (merge) |
| `branch promote --branch T --promote --candidate C --hash H [--base-revision R]` | write | shared action `ws::runMergeAction` (promote) |
| `revision restore --target REF [--branch B] [--reason TEXT]` | write | `restoreVersion` on a `DocumentBridge` (the studio path) |
| `revision show [--revision ID]` | read | `snapshotAt` + `revisionMetadata` |
| `history list [--branch B] [--limit N]` | read | `WorkspaceService::history` |
| `history search [filters]` | read | `HistoryIndex::build` + `query` |

### Shared merge-and-promote action (FR-006)

New mg_core files `include/midigenesis/workspace/merge_action.h` and `src/workspace/merge_action.cpp`:
`runMergeAction(WorkspaceService&, const MergeActionRequest&) -> MergeActionOutcome` holds the sequence that today is
duplicated in `src/cli_ws/ws_cli.cpp` (cmdMergeOrPromote) and `src/mcp/song_workspace_tools.cpp` (mergeOrPromote):
stagePromotion / stageMerge, the staged report JSON, the conflict refusal, DocumentBridge attach, requireOrigin, the
commit against the reviewed token (commitPromotion / commitMerge) and the stored-version result. Both existing callers
are moved onto it (their own pre-checks, locking, labels and output framing stay); the studio handlers call it too.
Labels stay per entry point ("promote candidate", "Merge from S", MCP suffix "(MCP, launch grant)"; studio: "promote
candidate (studio cli)" / "Merge from S (studio cli)"); labels are not part of the content hash.

### Core changes in mg_studio_cli (localized)

- `Invocation` gains `baseRevision` (the validated `--base-revision`, so merge/promote can require it) and
  `errorResult` (a result object emitted together with an error, used for the conflict report). Trailing members.
- `run()`: `promote` joins the value-less flags; one forwarding line passes this feature's options (`from`, `to`,
  `name`, `kind`, `candidate`, `hash`, `target`, `reason`, `limit`, `before`, `author`, `role`, `provider`, `model`,
  `since`, `until`, `instrument`, `section`, `decision`, `promote`) into params; `emit()` prints `result` beside
  `error` when the handler supplied `errorResult` (allowed by docs/cli/schema/studio-envelope.schema.json).
- `exitCodeFor`: exact-code mappings only (no new exit code): `ws.restore.unknown`, `ws.switch.unknown`,
  `ws.search.query`, `ws.diff.unknown`, `ws.version.unknown` -> 2; `ws.restore.nothing`, `ws.switch.archived` -> 7.
- `addBuiltinCommands` calls `addBranchCommands(r)` (declared in studio_core.h).

### Files

- `src/cli/studio_branch.cpp` (new): the ten handlers, their catalog records and `addBranchCommands`.
- `src/cli/studio_core.h`, `src/cli/studio_core.cpp`, `src/cli/studio_commands.cpp`: the localized edits above.
- `include/midigenesis/workspace/merge_action.h`, `src/workspace/merge_action.cpp` (new, mg_core, Qt-free).
- `src/cli_ws/ws_cli.cpp`, `src/mcp/song_workspace_tools.cpp`: callers moved onto the shared action.
- `tests/cli/studio/branch/studio_branch_core_check.cpp` (core.r6_studio_branch), `tests/cli/studio/branch/test_r6_studio_branch.cpp`
  (cli.r6_studio_branch); registration in tests/core/CMakeLists.txt and tests/cli/CMakeLists.txt.
- `docs/lab/reference/cli/command-catalog.md` regenerated (`r6_studio_catalog_check docs ... --write`).
- `docs/cli/README.md`: the command list mentions the new groups (if the docs check requires it).

### Fixtures

Built in the tests (no committed binary fixtures): main with one Lead track (8 bars, one note per bar, verse/chorus);
draft `idea` forked from main; variants Clean (idea bar 1, main bar 2), Conflict (both bar 1, different), Locked
(Lead track locked on main after the fork), LockedSection (chorus locked on main, idea changes bar 5), Candidate (an
assistant candidate saved with `saveCandidate` on its own draft branch) and History (three person versions plus the
candidate). The core test builds each fixture twice with a seeded IdGenerator so revision ids agree between copies; the
cli test builds each once on disk and copies the files byte for byte.

## Test mapping and evidence

| Scenario | Test |
|---|---|
| US1 sc. 1, 2 (same revisions as R6-025 and studio path) | cli.r6_studio_branch (persistent copies: studio family vs `midigenesis_ws merge/promote` vs studio path); core.r6_studio_branch (in memory: studio family vs studio path) |
| US1 sc. 3 (no flag / no branch), 4 (conflicts, locked), 5 (stale), 6 (no base), 7 (dry run) | core.r6_studio_branch and cli.r6_studio_branch (byte-identical workspace) |
| US2 sc. 1-5 (restore, show) | core.r6_studio_branch (restore equals studio restore path; history intact); cli.r6_studio_branch (persistent) |
| US3 sc. 1-5 (create, list, switch, diff) | core.r6_studio_branch |
| US4 sc. 1-3 (history list, search) | core.r6_studio_branch |
| FR-011 catalog | existing core.r6_studio_catalog_* / cli.r6_studio_catalog_sufficiency / governance.r6_studio_catalog_docs |
| FR-006 existing callers unchanged | cli.r6_ws_promote_merge, mcp.r6_promote_merge |

Evidence: `.autonomy/evidence/MG-690/` holds the cli.r6_studio_branch transcript (the test writes it next to its work
folder; copied with command, exit code, log sha256 and revision), the named-test run log and the full Release ctest log.

## Assumptions

- `--base-revision` is the revision id of the target head (R6-061 compare-and-run); merge/promote convert it to the
  head's revision token for the service's compare-and-commit, under the project write lock.
- Merge and promote require `--base-revision` unless `--dry-run` (R6-025's `--apply` needs `--base`); restore and
  create accept it optionally.
- `--candidate` accepts a revision id, or a branch name whose head is the candidate (resolved to that head's id first);
  `--hash` is always required (the content the person reviewed).
- A dry run applies the action to the copy and reports the would-be revision; exit code equals the real run's (also
  for conflicts: 7).
- `branch create` default kind draft, default source the head of `--branch` (default main); a source that is a named
  version uses createBranchFromVersion.
- `history list` default limit 50 (1..1000); `history search` default limit 200 (service default), `--branch` filters
  versions recorded on that branch.
- Integer options travel as strings with a digit pattern (as `analyze seeds --n`).
- Commands run on `--input FILE` and on the Qt-free host too (in-memory copy; nothing persisted).

## Known issues

- Analyze round 1 LOW: FR-012 (offline) has no dedicated test; no network or provider code is touched by this feature.

## Project Structure

### Documentation (this feature)

```text
specs/690-mg-690-branch-promote-merge-restore-and-history-command/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/studio-branch.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/merge_action.h   (new)
src/workspace/merge_action.cpp                 (new, mg_core)
src/cli/studio_branch.cpp                      (new, mg_studio_cli)
src/cli/studio_core.h|.cpp, studio_commands.cpp (localized edits)
src/cli_ws/ws_cli.cpp, src/mcp/song_workspace_tools.cpp (callers of the shared action)
tests/cli/studio/branch/                       (new tests)
```

**Structure Decision**: existing layout; one new studio handler file, one new mg_core action.

## Complexity Tracking

No constitution violation.
