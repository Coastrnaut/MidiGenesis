# Tasks: Role task and proposal commands (MG-688)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/studio-roles.md, quickstart.md
**Tests**: required (test-first).

## Phase 1: Setup

- [x] T001 Create tests/cli/studio/roles/roles.cmake (included from tests/CMakeLists.txt) registering core.r6_studio_role_run and core.r6_studio_proposal_accept (mg_core_tests program r6_studio_roles_check, modes role_run|proposal_accept, links mg_studio_cli) and cli.r6_studio_roles (mode cli, midigenesis_ws, Qt bin on PATH)

## Phase 2: Foundational

- [x] T002 Declare `addRoleCommands` and `addProposalCommands` in src/cli/studio_core.h, register them in src/cli/studio_commands.cpp, map options `--task`, `--events` (flag), `--base`, `--max-turns`, `--state` to params in src/cli/studio_core.cpp, add exact exit rows `studio.role.provider_required` and `studio.proposals.not_staged` (7)
- [x] T003 Proposal record helpers (event payload `mg.studio.proposal/1`: id, role, task "<= 2000 bytes", base_revision, candidate_branch, candidate_hash, tool, state "staged|accepted|rejected", at, reason, accepted_revision; events `studio.proposal.staged|accepted|rejected`; latest event per id is the state) in src/cli/studio_proposals.cpp with a small shared header src/cli/studio_proposal_records.h

## Phase 3: User Story 1 - List and inspect roles (P1)

- [x] T004 [US1] Write mode `role_run` part 1 of tests/cli/studio/roles/roles_check.cpp: `role list` = 20 roles; `role show <role>` tools with classes; unknown role exits 2
- [x] T005 [US1] Implement `role list|show` in src/mcp/studio/studio_roles.cpp

## Phase 4: User Story 2 - Role run stages proposals (P1)

- [x] T006 [US2] Extend mode `role_run`: a generated mock script whose first reply calls `song_propose` (token from the snapshot) and second ends the turn; run on an in-memory song; result outcome `staged`, one proposal, main head unchanged; without `--provider` exit 7; failing mock (timeout) exit 10 and nothing staged; a tool outside the subset refused in the loop; `--events` lines on stderr
- [x] T007 [US2] Implement `role run` (provider via `resolveProvider`, tools via `mcp::buildRoleClientTools`, `ai::runToolLoop` with maxIterations 4 (2..8 from `--max-turns`), staged events for `--project`) in src/mcp/studio/studio_roles.cpp

## Phase 5: User Story 3 - Accept or reject (P1)

- [x] T008 [US3] Write mode `proposal_accept` of tests/cli/studio/roles/roles_check.cpp on a persistent-like store (the in-process host double with a MemoryWorkspaceStore project): list/show; accept on head exits 0 and main content equals the proposal; accept again 7 not_staged; stale base 7; lock added on main after staging then accept with the new head as base exits 7 naming the lock; reject then accept 7; accept without --base 2; dry-run accept writes nothing
- [x] T009 [US3] Implement `proposals list|show|accept|reject` (accept through `ws::runMergeAction` promote into main after the explicit base check) in src/cli/studio_proposals.cpp
- [x] T010 [US3] Write mode `cli` (cli.r6_studio_roles): the quickstart through midigenesis_ws on a temporary project; transcript

## Phase 6: Polish

- [x] T011 Coverage-map entries, regenerated studio action audit and command catalog (docs/lab/reference/cli/)
- [x] T012 Test-count check (3 named tests), run them, write .autonomy/evidence/MG-688/; checklist count 0

## Dependencies

T002-T003 before the stories; US2 needs US1's file; US3 reuses US2's staging.

## Implementation strategy

US1 and US2 first (staging without commit is the core guarantee), then the accept path.
