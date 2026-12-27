# Tasks: studio role run on a draft names what it read (MG-4150)

**Input**: specs/4150-mg-4150-role-run-on-a-draft/ (spec.md, plan.md, research.md, data-model.md, contracts/role-run-branch.md,
quickstart.md)
**Tests**: requested (FR-007): one user-path test per AC, each with its planted fault. Tests first; no build until gate.lock is
gone; one build for the branch, shared with MG-4154 and MG-4117.

## Phase 1: Setup

- [X] T001 Read src/mcp/studio/studio_roles.cpp (tools built at :225, answers at :240-247 and :306-307) and
  include/midigenesis/mcp/role_tools.h (RoleToolBinding, RoleToolRun::boundBranch/readRevision, mcp.roletools.branch)

## Phase 2: Foundational (tests first)

- [X] T002 Create tests/cli/studio/roles/role_draft_check.cpp: a memory project with a song on main and draft `alt-1` (one more
  track, "DraftLead"), a mock script (mg.mock_script v1) that calls the song summary and song read tools then ends, runStudio
  helper over the studio command line with the in-process mock provider; modes draft|read|unknown|note
- [X] T003 Register the program and cli.studio.role_draft_{draft,read,unknown,note} (PASS_REGULAR_EXPRESSION
  "role_draft_check: OK <mode>", TIMEOUT 600) in tests/cli/studio/roles/roles.cmake

## Phase 3: User Story 1 - Run a role on a draft (P1)

**Independent test**: cli.studio.role_draft_draft

- [X] T004 [US1] Mode `draft` in tests/cli/studio/roles/role_draft_check.cpp: `--branch alt-1 --events`; both song tool events
  carry `read_from` {branch alt-1, draft head}; the summary names DraftLead; planted fault: the same events from a run without
  `--branch` (binding dropped) are rejected by the same checker
- [X] T005 [US1] Add `branch` to the closed params of `role run` and pass `mcp::RoleToolBinding{branch}` to
  buildRoleClientTools in src/mcp/studio/studio_roles.cpp
- [X] T006 [US1] Copy `read_from` from the transcript's tool results into the `--events` tool lines in
  src/mcp/studio/studio_roles.cpp

## Phase 4: User Story 2 - The answer names what was read (P1)

**Independent test**: cli.studio.role_draft_read

- [X] T007 [US2] Mode `read`: main run, draft run and draft dry run each have `read` {"branch", "revision"} equal to that branch's
  head; main run's other fields as before (main_head, main_unchanged); planted fault: an answer with `read` erased is rejected
- [X] T008 [US2] Write `read` from RoleToolRun boundBranch/readRevision in the dry-run, end and failure answers of
  src/mcp/studio/studio_roles.cpp; catalog output field `read`

## Phase 5: User Story 3 - Unknown branch refused first (P2)

**Independent test**: cli.studio.role_draft_unknown

- [X] T009 [US3] Mode `unknown`: `--branch nowhere` exits 2 `studio.usage.role_branch`, provider calls 0 (mock script unused),
  proposals 0; a song opened with `--input` and `--branch alt-1` is refused the same way; planted fault: a refusal answer after a
  provider call (provider_calls 1) is rejected
- [X] T010 [US3] Map mcp.roletools.branch to studio.usage.role_branch (exit 2) before the loop in src/mcp/studio/studio_roles.cpp
  (exit 2 comes from the studio.usage. prefix, studio_core.cpp:176; no new mapping needed)

## Phase 6: User Story 4 - Proposing note beforehand (P2)

**Independent test**: cli.studio.role_draft_note

- [X] T011 [US4] Mode `note`: a proposing role with `--branch alt-1 --dry-run` has `draft_note` with the exact sentence and
  provider_calls 0, also as a warning of the real run; on main and for a non-proposing role there is no `draft_note`; planted
  fault: a dry-run answer with the note erased is rejected
- [X] T012 [US4] Add `draft_note` ("proposing is not possible on a draft: proposals are made against main's head, so this run on
  '<branch>' can stage none") and the warning in src/mcp/studio/studio_roles.cpp; catalog output field `draft_note`; help text
  for `--branch`

## Phase 7: Polish

- [X] T013 [P] One sentence on `studio role run --branch` in docs/cli/README.md
- [X] T014 (2026-12-24: built at 5ae0ef074e; catalog, CLI reference and interface index renewed in e3f1de2194; role_draft, r6_studio_role, propose_only and catalog tests passed, group-logs/g4/test-lists-1.log and test-lists-2.log) After gate.lock is gone: one build for the branch (`--target mg_core_tests mg_studio_cli`, -j 5, through the token),
  regenerate tests/resources/generated/reference/cli/command-catalog.md, cli-reference.md and interface-index.json, then
  `ctest -R "role_draft|r6_studio_role|propose_only|catalog|interface_index"` through the test pool

## Dependencies

T001 → T002/T003 → each story's test task before its code tasks → T014. Stories 1-4 touch the same source file, so their code
tasks run in order (T005, T006, T008, T010, T012). T013 is independent.

## Implementation Strategy

MVP is US1 + US2 (the fault itself); US3 and US4 complete the acceptance. All on fix/album-job-faults; commit after each task.
