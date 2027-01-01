# Tasks: commit_song refuses a proposal made on an older song (MG-4736)

**Input**: Design documents from `specs/4736-mg-4736-commit-song-refuses-old-proposal/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/commit-song.md, quickstart.md

**Tests**: wanted. They are written first and go through the MCP server.

## Phase 1: Setup

- [ ] T001 Register the check program and `mcp.mg4736.older_proposal_refused`, `mcp.mg4736.proposed_again_commits` and `mcp.mg4736.current_proposal_commits` in tests/workspace_bridges.cmake beside core.mcp_session_song_mg3757

## Phase 2: User Story 1 - The other change stays in the song (P1)

**Goal**: an older proposal is refused whichever revision the caller names. **Independent Test**: `mcp.mg4736.older_proposal_refused`

- [ ] T002 [US1] Write `older_proposal_refused` in tests/core_standalone/mcp_old_proposal_check.cpp: A and B on revision 2 through `workspace.revise_song`, A committed, B refused naming revision 3 and naming revision 2; revision, history length and A's notes read back unchanged (FR-001, FR-003)
- [ ] T003 [US1] (delivered by MG-4670 on main; nothing to take over) Compare the proposal's `baseToken` with the head of the writing branch in `WorkspaceSessions::commitSong`, src/mcp/workspace.cpp, before the request is built (FR-001); name the refusal in the comment in include/midigenesis/mcp/workspace.h
- [ ] T004 [US1] Write `current_proposal_commits` in tests/core_standalone/mcp_old_proposal_check.cpp: one proposal commits; the same one again is `mcp.workspace.unknown_proposal` with no new revision; a current proposal with another named revision keeps the service's refusal and still commits afterwards (FR-004)

## Phase 3: User Story 2 - The refusal says how to go on (P1)

**Goal**: the text names both revisions and the next call. **Independent Test**: `mcp.mg4736.proposed_again_commits`

- [ ] T005 [US2] (the text is MG-4670's on main; only the check is left) Write the text of contracts/commit-song.md in src/mcp/workspace.cpp (FR-002) and check it in `older_proposal_refused`, the repeated call included
- [ ] T006 [US2] Write `proposed_again_commits` in tests/core_standalone/mcp_old_proposal_check.cpp: B's transaction again on the revision that the refusal names, committed; both changes are in the song (FR-002, SC-002)

## Phase 4: Polish

- [ ] T007 Put the fault back (no comparison in src/mcp/workspace.cpp), run mcp.mg4736.*, see `older_proposal_refused` fail, take the fault out again (SC-003)
- [ ] T008 Run the song tools' existing checks and the MCP suites (SC-004)
- [ ] T009 Compare the table in specs/4736-mg-4736-commit-song-refuses-old-proposal/research.md with the code once more after the last merge (FR-005) and the routes of its section R4 (FR-006)

## Dependencies

T001 and T002 before T003; T003 before T005; T005 before T006; T007 to T009 last. No task runs in parallel: the tests share one file.

## Implementation strategy

User story 1 alone already stops the loss; user story 2 gives the refusal its words.
