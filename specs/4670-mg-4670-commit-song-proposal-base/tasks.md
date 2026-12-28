# Tasks: MCP commit_song refuses a proposal prepared on an older version (MG-4670)

**Input**: `specs/4670-mg-4670-commit-song-proposal-base/` (spec.md, plan.md, research.md, data-model.md,
contracts/commit-song-refusal.md, quickstart.md)

**Tests**: requested by the spec (every FR has a planted-fault test).

## Phase 1: Setup

- [X] T001 Merge the current integration tip into the feature branch and configure the slot (`cmake --preset windows-msvc-ninja`) so `mg_core_tests` builds incrementally; no CMake change is expected (test target already registered at tests/workspace_bridges.cmake:118-122)

## Phase 2: Foundational

None: the proposal record already carries its base (`SongProposal::baseToken`, src/mcp/workspace.cpp:596).

## Phase 3: User Story 1 - An assistant's second proposal never undoes its first (P1) MVP

**Goal**: a proposal whose base is not the head is refused `ws.service.stale` whatever token the caller passes.
**Independent test**: `ctest -R "^core\.mcp_session_song_mg3757$"`.

- [X] T002 [US1] Add the new-head case to tests/core_standalone/mcp_session_song_check.cpp after the existing stale block (:180-195): revise A and B on rev2, commit A (rev3), commit B with base_revision rev3 → `ws.service.stale`; `workspace.open_song` still reports rev3 and A's change (FR-001, SC-001); run it red first
- [X] T003 [US1] Add the on-head case to tests/core_standalone/mcp_session_song_check.cpp: proposal C revised on rev3 and committed with rev3 → one new revision, proposal removed (FR-004)
- [X] T004 [US1] In `WorkspaceSessions::commitSong` (src/mcp/workspace.cpp:606-630), after the proposal lookup and before the ChangeRequest is built, read `song.service->snapshot(kSongBranch)` and refuse `ws.service.stale` when `p->second.baseToken != head->token.str()`; keep the role-restriction check first (FR-001)
- [ ] T005 [US1] Planted faults FR-001 and FR-004: remove the comparison (T002 turns red), compare against the first revision (T003 turns red); restore; record both outcomes in the commit message

## Phase 4: User Story 2 - The refusal says what to do (P2)

**Goal**: the refusal names both tokens, asks for a new proposal and keeps the refused proposal.
**Independent test**: same ctest name.

- [X] T006 [US2] Extend the T002 case in tests/core_standalone/mcp_session_song_check.cpp: the refusal text contains rev2 and rev3; committing B again with rev3 is again `ws.service.stale`, not `mcp.workspace.unknown_proposal` (FR-002, FR-003)
- [X] T007 [US2] Write the refusal message in src/mcp/workspace.cpp per contracts/commit-song-refusal.md (draft text; add it to the owner wording list in the commit message) and return before `song.proposals.erase(p)` (FR-002, FR-003)
- [ ] T008 [US2] Planted faults FR-002 and FR-003: drop the base token from the message; erase the proposal before refusing; each turns T006 red; restore

## Phase 5: Polish and cross-cutting

- [ ] T009 Studio regression (FR-005): run `mg_studio_tests test_composer_session staleApprovalAndUndo` offscreen (tests/gui/test_composer_session.cpp:265) and the MCP suite (`ctest -R "^(core\.mcp_|mcp\.)"`), per cycle-time rule 2 (src/mcp changed)
- [ ] T010 Run quickstart.md and the part's user-path test through the real MCP stdio host (`tests/mcp/ws_stdio_flow_test.cpp` style): two proposals, commit one, the other refused with the text seen by the caller

## Dependencies

T001 → T002, T003 → T004 → T005 → T006 → T007 → T008 → T009 → T010. US2 builds on US1's comparison.

## Parallel opportunities

T002 and T003 edit the same file (not parallel). T009's two runs may run together under the test token pool.

## Implementation strategy

MVP is US1 (T001-T005): it closes the lost-work path. US2 adds the message and the kept proposal in the same function.
