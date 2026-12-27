# Implementation Plan: A refused suggestion leaves no draft branch behind (MG-4109)

**Branch**: `fix/draft-merge-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`saveCandidate` (src/workspace/workbench_bridge.cpp:59) runs its early checks, then `service.createBranch(...)` (its own
write transaction: branch record and `branch.created` event, committed) and then `service.commit(...)` (a second
transaction). Every refusal of the second (the identity-keyed lock check at service.cpp:606-617, locked music, a stale base,
a store failure, a failed id) leaves the first behind. Fix: one new service operation that writes the branch, its event and
the first version in one write transaction, used by `saveCandidate` when it makes a new draft.

1. src/workspace/service.cpp: split `branchAt` (:951-1015) into `writeBranch(StoreTransaction& w, ...)` (every check and
   write, no store commit) and `branchAt` (opens the transaction, calls it, commits; behaviour unchanged). Add
   `commitOnNewBranch(name, kind, from, request, caller)`: one transaction, `writeBranch`, then `writeCommit` on the new
   branch (`request.branch` = its name), then the store commit. Any error before the store commit returns with the
   transaction rolled back (store contract, store.h:5).
2. include/midigenesis/workspace/service.h: declare both (public `commitOnNewBranch`, private `writeBranch`).
3. src/workspace/workbench_bridge.cpp: the new-draft path calls `commitOnNewBranch`; the leftover path (MG-560) keeps
   `commit` on the existing draft. The early checks stay.

A failed id is covered by construction: `writeBranch` and `writeCommit` take their ids before any write of the one
transaction, and an error returns before the store commit (analysis U1). The same-named lock case reaches the version
check only through a caller that hands in its own lock list (analysis I1); every current door rebuilds the list.

The service file is shared: another agent (a907, slot 4) owns the approval part of service.cpp. This change touches only
the branch part (`branchAt` and a new function after it) and the private declarations; the lead is told the lines.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (Qt-free); mg_mcp for the MCP door; mg_workspace_qt (SQLite)
for the second-reader test only | **Testing**: CTest: Qt-free core check, MCP check, Qt check on a project file |
**Constraints**: mg_core never links Qt; no schema change; no event or record format change | **Scope**: about 40 lines.

## Constitution Check

- Qt-free core: the service and the bridge stay in mg_core. PASS.
- Transactional changes (Round 3 rules: atomic validated commits): the fix makes the suggestion's write atomic. PASS.
- Locks and permissions: unchanged; the same checks refuse, only nothing is left. PASS.
- Fixture hashes: no format change. PASS.

## Project Structure

```text
src/workspace/service.cpp, include/midigenesis/workspace/service.h   # writeBranch, commitOnNewBranch
src/workspace/workbench_bridge.cpp                                   # saveCandidate uses it
tests/core_standalone/mg4109_draft_together_check.cpp                # AC-1, AC-2, AC-4, planted old order
tests/core_standalone/mg4109_draft_together_mcp_check.cpp            # AC-1 through MCP song.propose
tests/qt/mg4109_draft_second_reader_check.cpp                        # AC-3 on a project file with a second opening
tests/merge_faults_r7.cmake                                          # registration
```

## Doors

All callers of `saveCandidate` get it: MCP `song.propose` (song_workspace_tools.cpp:139), `mgl.compile_candidate`
(authoring_tools.cpp:188), `studio part` (studio_part.cpp:60), the composer session (composer_session.cpp:786), the
candidate store (candidate_store.cpp:260), the full-song workflow (full_song_workflow.cpp:530), parallel roles
(parallel_roles.cpp:572), critique revisions (durable_critique.cpp:434), partial acceptance (selective_acceptance.cpp:244).
