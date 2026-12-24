# Tasks: MG-3953 A song refined over MCP can be proposed by its candidate id

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/song-propose.md](contracts/song-propose.md)

## Phase 1: Setup

- [x] T001 Register `mcp.propose_candidate` in tests/workspace_bridges.cmake and tests/governance/gate_core_step/core-step-dropped-tests.tsv (its row in tests/test-audit.tsv is written from the build, T014)

## Phase 2: Foundation

- [x] T002 Add the offered song (root id `song`, name `song/<title>`, "printable characters only, at most 64"), the song token of an opened project and the discarded ids ("at most 256, oldest dropped first") to include/midigenesis/mcp/workspace.h and src/mcp/workspace.cpp
- [x] T003 List the song of the workspace in `workspace.list_projects` in src/mcp/tools/workspace_tools.cpp

## Phase 3: User Story 1 - Propose a refined song by its id (P1)

**Goal**: the chain works. **Independent test**: `mcp.propose_candidate`, chain part.

- [x] T004 [US1] Write the chain part of tests/core_standalone/mcp_propose_candidate_check.cpp: list, open, refine, keep, propose, approve; committed notes equal the candidate's; same content hash as by text; planted: the unchanged song is proposed
- [x] T005 [US1] Add the form of `song.propose` with a candidate to include/midigenesis/mcp/song_workspace.h and src/mcp/tools/song_workspace_tools.cpp
- [x] T006 [US1] Give the song server sessions without folders and the new form in src/cli_ws/mcp_main.cpp

## Phase 4: User Story 2 - The rules of a normal proposal hold (P1)

**Goal**: stale and locked proposals are refused. **Independent test**: `mcp.propose_candidate`, rules part.

- [x] T007 [US2] Add the rules part to tests/core_standalone/mcp_propose_candidate_check.cpp: song moved on (old and new base revision), locked note named, no leave to propose, main unchanged; 0 new branches; planted: start revision read at the proposal, lock check left out
- [x] T008 [US2] Compare the song token of the candidate's project, the base revision and the head in src/mcp/tools/song_workspace_tools.cpp

## Phase 5: User Story 3 - A wrong id is named (P2)

**Goal**: one code per cause. **Independent test**: `mcp.propose_candidate`, ids part.

- [x] T009 [US3] Add the ids part to tests/core_standalone/mcp_propose_candidate_check.cpp: unknown, discarded, undone, other session, other music, both inputs, neither, each half of the pair; planted: with both given, the score is used
- [x] T010 [US3] Give each cause its code in src/mcp/tools/song_workspace_tools.cpp in the order of the contract

## Phase 6: User Story 4 - Proposals by text stay as they are (P1)

**Goal**: no change for existing callers. **Independent test**: the existing song tool checks.

- [x] T011 [US4] Add to tests/core_standalone/mcp_propose_candidate_check.cpp: the same calls by text give the same answers in both forms, the roles' entry has the wording and fields of before; planted: an empty call is accepted
- [x] T012 [US4] Let the audit of the tools read the entry of the song server in src/mcp/studio/studio_toolsafety_audit.cpp and renew the one changed entry of its recorded list tests/cli/studio/toolsafety/census.golden.json

## Phase 7: Finish

- [x] T013 Describe the chain in docs/mcp/README.md and docs/cli/README.md
- [X] T014 Build the touched targets, write the row of tests/test-audit.tsv and the generated references from the build, run the tests of quickstart.md, and walk the chain once with the built song server on a temporary workspace (written as the case refinedSongById of tests/mcp/ws_stdio_flow_test.cpp) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: mcp.propose_candidate #4277, core.mcp_song_workspace_standalone #4276, mcp.ws_stdio_flow #726 (case refinedSongById), test_mcp_role_tools #1123, test_mcp_workspace #1125, cli.r6_toolsafety_audit #3289, governance.interface_index #724 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Dependencies

T002 and T003 before T005. US2 and US3 need T005. US4 needs T005 only for the comparison of both forms.

## Parallel examples

T006 and T012 touch different files and can go side by side after T005.

## Implementation strategy

First US1 with US2 (a proposal that cannot do more than one by text), then US3, then US4.

## Phase 8: Convergence

- [x] T015 Open the song as it is at the moment of opening, also when it moved on after it was listed, in src/mcp/tools/workspace_tools.cpp and src/mcp/workspace.cpp per FR-002 (partial)
- [x] T016 Test a candidate made from a candidate, a candidate equal to the song, and a song that moved on between listing and opening in tests/core_standalone/mcp_propose_candidate_check.cpp per Edge Cases (partial)
