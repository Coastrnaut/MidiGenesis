# Tasks: A refused suggestion leaves no draft branch behind (MG-4109)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/draft-together.md, quickstart.md
**Tests**: required (fault brief: a test on the user's way for each AC, each with its planted fault)

CTest regex: `^ws\.mg4109_|^workspace\.workbench|^core\.workspace_workbench`

Planted fault PF-1 ("branch before the commit"): a helper in each check runs the old two steps (`createBranch` of the draft,
then `commit` of the candidate) on the same refused or failing candidate; the check asserts that this leaves 1 branch and 1
record more (core) or that the second reader sees the draft without a version between the two steps (Qt).

## Phase 1: Setup

- [X] T001 Register `ws.mg4109_draft_together` (mg_core_tests, mg_core), `ws.mg4109_draft_together_mcp` (inside `if(TARGET mg_mcp)`) and `ws.mg4109_draft_second_reader` (mg_qt_tests, mg_core mg_workspace_qt Qt6::Core Qt6::Sql, inside `if(MIDIGENESIS_BUILD_QT)`, Qt PATH environment) in tests/merge_faults_r7.cmake

## Phase 2: Foundational

- [X] T002 src/workspace/service.cpp: move the body of `branchAt` into `writeBranch(StoreTransaction& w, std::string name, BranchKind kind, std::string_view from, const std::optional<NamedVersion>& version, const Actor& caller)` (checks, ids, branch record, `branch.created` event, no store commit); `branchAt` opens the transaction, calls it and commits (unchanged behaviour)
- [X] T003 src/workspace/service.cpp: add `commitOnNewBranch(std::string name, BranchKind kind, std::string_view from, ChangeRequest request, const Actor& caller)`: read-only check, one write transaction, `writeBranch`, `request.branch = rec.name`, `writeCommit`, store commit; any error returns before the store commit
- [X] T004 include/midigenesis/workspace/service.h: declare `commitOnNewBranch` (public, with its contract comment) and `writeBranch` (private)
- [X] T005 src/workspace/workbench_bridge.cpp: in `saveCandidate`, the new-draft path calls `commitOnNewBranch(name, BranchKind::Draft, head.revision.id.str(), req, agent)`; the leftover path (MG-560) keeps `commit`; comment names MG-4109

## Phase 3: User Story 1 - a refused suggestion leaves nothing (P1)

- [X] T006 [P] [US1] tests/core_standalone/mg4109_draft_together_check.cpp: two tracks named "Guitar" (the first locked), a candidate that also marks the second locked while its envelope keeps the head's lock list (the early check passes, the version check refuses) -> `saveCandidate` refused `ws.service.not_permitted`, branch and event counts unchanged; the same for two sections named "verse"; PF-1 with the old two steps: +1 branch, +1 event
- [X] T007 [P] [US2] tests/core_standalone/mg4109_draft_together_mcp_check.cpp: MCP `song.propose` (permission `candidate.write`) with a valid score JSON and `failNextCommitForTest()` planted -> an error naming `ws.store`, counts unchanged; the same score again -> stored, one branch and two records more

## Phase 4: User Story 2 - a storage failure leaves nothing (P1)

- [X] T008 [US2] mg4109_draft_together_check.cpp: `MemoryWorkspaceStore::failNextCommitForTest()`, a valid candidate -> `saveCandidate` returns a `ws.store.*` error, counts unchanged; PF-1 (old steps, failure planted at the second): +1 branch, +1 event

## Phase 5: User Story 3 - the second reader (P2)

- [X] T009 [US3] tests/qt/mg4109_draft_second_reader_check.cpp: a song file opened twice (`SqliteWorkspaceStore::open` two times); save through the first: the second sees the draft with the candidate as head; a refused candidate: the second sees no new branch; PF-1: between the old two steps the second sees a draft whose head is its start (empty)

## Phase 6: User Story 4 - older leftovers (P3)

- [X] T010 [US4] mg4109_draft_together_check.cpp: plant an empty draft as the old order left it (name `<stem>-<sequence>` at `head`); it is listed and its snapshot readable; a refused candidate leaves it (counts unchanged); a valid one is stored on it (same branch name, no new branch); planted removal of the draft fails the listing (caught)

## Phase 7: Polish

- [X] T011 Build (after the gate) only `mg_core_tests` and `mg_qt_tests` through the token and run the regex with -DPOOL=test (met: built and run by the gate on 2545c2dbc6, not by a token run: ws.mg4109_draft_second_reader, ws.mg4109_draft_together, ws.mg4109_draft_together_mcp, core.workspace_workbench_bridge_standalone passed, judged by the independent reader 2026-12-23)

## Dependencies

T002-T005 before T006-T010. T006, T008, T010 share one file; T007 and T009 are separate files.

## Phase 8: Test-run corrections

- [X] T012 tests/core_standalone/mg4109_draft_together_check.cpp: AC-1 expects `ws.envelope.locks` (the early check in saveCandidate, before any branch), not `ws.service.not_permitted`, as the q-try build showed; spec Clarifications and AC 1.1 corrected

- [X] T013 Reader's finding (2026-12-22): no test of `saveCandidate` itself would fail if it wrote the branch first and the
  version second again. New MemoryWorkspaceStore test hooks `failCommitAfterForTest(n)` and `publishedCommitsForTest()`
  (store.h/store.cpp). `checkOneStep` in mg4109_draft_together_check.cpp: a save is one published commit; with one commit let
  through and the next failing, the save is whole and no new draft is left without its version; PF-3 runs the old order under
  the same hook and must leave such a draft per FR-001, FR-002
