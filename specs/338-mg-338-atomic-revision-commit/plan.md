# Implementation Plan: MG-338 Atomic revision commit

**Branch**: `worktree-agent-a1c82768e324ac8e8` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Extend the MG-322 storage port with the orchestration records the decision trail needs (sessions, tasks, candidates,
proposals, decisions; insert, read, conditional proposal status change) in both the memory reference store and the
SQLite adapter, and let a change request carry a decision that `WorkspaceService::commit` writes in the same
transaction as the version blobs, revision, parents, head move, proposal approval and event. The MG-337 statement hook
gains a phase (before / after execution). A fixture tool runs one approval commit with a fault at every statement in
both phases on identical deterministic workspaces; an independent Python sqlite3 oracle classifies every resulting file
as exactly the before or after state (SQLite's own I/O-error loop, S553, applied at statement level).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3 (oracle, test-time only)
**Primary Dependencies**: mg_core workspace; mg_workspace_qt (Qt Core + Qt Sql); orchestration workbench (plan fixture)
**Storage**: existing schema 0001 tables (no migration)
**Testing**: `core.workspace_atomic_standalone` (memory store: decision trail, proposal rules, permissions, injected
commit failure); `test_workspace_atomic` (QtTest on files: same rules on SQLite, phase hook, in-process matrix
spot-checks); `governance.workspace_fault_oracle` (fixture `workspace_fault_fixture` + Python oracle, full matrix)
**Constraints**: core Qt-free; fault hook test-only (default empty); identical semantics in both stores
**Scale/Scope**: about 20 statements x 2 phases per matrix run

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free core | Pass: records/port/service in mg_core; adapter in mg_workspace_qt |
| III Modular | Pass: storage behind the port; no GUI change |
| IV Bounded input | Pass: rationale <= 2000 bytes, schema CHECKs, bound parameters |
| V Test-first | Pass: red phase logged |
| VI Honest | Pass: statement-level faults in one process; no power-cut claim |
| VII Privacy | Pass: records hold ids, hashes and bounded text only |
| Studio 2.0 human control | Pass: only the person approves; agents cannot attach approve decisions |

Post-design re-check: pass.

## Design

- Records (store.h): `SessionRecord`, `TaskRecord`, `CandidateRecord`, `ProposalRecord`, `DecisionRecord` with enums
  and name functions mirroring the schema CHECK values.
- Port additions: `StoreReader::session/task/candidate/proposal(id)`, `decisions(limit)` newest first;
  `StoreTransaction::insertSession/insertTask/insertCandidate/insertProposal/insertDecision`,
  `setProposalStatus(id, expected, next, at)` (ws.store.constraint when the current status differs).
- Service: `DecisionInput{kind, proposal, rationale}` in `ChangeRequest::decision`; `CommitResult::decision`.
  Validation in `prepare()` (kind, permissions, rationale size, proposal existence and pending status); writes after
  the event inputs are known; event payload gains `decision`.
- Hook: `StatementInfo::phase` (`Before`, `After`); the adapter calls the hook before and after each statement; an
  after-phase error is returned although the statement ran.
- Fixture `tests/tools/workspace_fault_fixture.cpp`: deterministic `IdGenerator` and clock; setup = create workspace,
  one manual edit, session/task/candidate/proposal; approval = attached-plan envelope (plan from the MGL workbench
  loader) + approve decision. Runs: baseline (setup only), clean (approval, observing hook), and k x phase faults.
- Oracle `tests/scripts/test_workspace_fault_oracle.py`: canonical per-table digest (rows sorted, `*_at` columns and
  `durability.verified` events excluded), checks per spec FR-008 and SC-001..003.

## Project Structure

```text
include/midigenesis/workspace/store.h, service.h; src/workspace/store.cpp, service.cpp
include/midigenesis/workspace_qt/sqlite_store.h; src/workspace_qt/sqlite_store.cpp
tests/core_standalone/workspace_atomic_check.cpp (new)
tests/workspace_qt/test_workspace_atomic.cpp (new); tests/workspace_qt/test_workspace_durability.cpp (phase filter)
tests/tools/workspace_fault_fixture.cpp (new); tests/scripts/test_workspace_fault_oracle.py (new); tests/CMakeLists.txt
docs/round3/research/mg-338-atomic-revision-commit.md; sources S553
```

## Complexity Tracking

Deterministic ids and clock in the fixture are needed so that independent files can be compared by content.
