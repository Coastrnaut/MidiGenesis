# Tasks: The critic's tools include the critique check and the MGL grammar, and every role is accounted for in a run (MG-2172)

**Input**: design documents in `specs/2172-mg-2172-role-orchestration-system-create/`
**Tests**: requested by the acceptance (two named backlog tests, each with a planted failing case).

## Phase 1: Setup

- [x] T001 Register test program `critic_tools_dispatch_check` (linked with mg_mcp) and tests `backlog.cap_0536.ac01_critique_subset_within_20_tools` (mode `critic_tools`) and `backlog.cap_0536.ac02_every_role_dispatched_or_listed` (mode `dispatch`) in tests/core/CMakeLists.txt

## Phase 2: User Story 1 - The critic's tools (P1)

**Goal**: independent_critic offers `evaluate.critique_support` (read, workspace, song-bound) and `mgl.grammar` (analyze, both, optional `code`), at most 16 tools.
**Independent test**: `backlog.cap_0536.ac01_critique_subset_within_20_tools`.

- [x] T002 [US1] Add the two entries to independent_critic in src/orchestration/roles/role_tools.cpp, with a comment that no benefit is claimed until measured (FR-008)
- [x] T003 [US1] Add `evaluate.critique_support` to kSongBoundTools in include/midigenesis/mcp/role_tools.h; in src/mcp/tools/role_tools.cpp let classifyTool skip `session_id` and `project_id` of a song-bound tool when not required, and limit the plain-chart answer conversion to `chart.*` tools
- [x] T004 [US1] In src/mcp/tools/critique_check_tools.cpp measure facts from the bound song's main head when there are no facts and no session_id and a song workspace is bound; refuse another project id with `mcp.critique.unknown_project`; an unreadable song fails with its error code
- [x] T005 [US1] Write mode `critic_tools` in tests/core_standalone/critic_tools_dispatch_check.cpp: both tools in the critic set with their classes and bindings, at most 16 entries, `validateRoleToolSets(inAppRegistry())` empty, the built critic tools call the critique check on a song workspace with only `critique` (`facts_source` song), a wrong project id refused, and a planted 17-tool critic set reported by `roleToolSetProblems`

## Phase 3: User Story 2 - Role dispatch record (P1)

**Goal**: `role_dispatch` in the coordinator session JSON names all 20 built-in profiles once.
**Independent test**: `backlog.cap_0536.ac02_every_role_dispatched_or_listed`.

- [x] T006 [US2] Declare `Json Coordinator::roleDispatchJson() const` and `std::vector<std::string> roleDispatchProblems(const Json&)` in include/midigenesis/orchestration/coordinator.h
- [x] T007 [US2] Implement both in src/orchestration/coordinator.cpp (reasons `dispatcher | not_runnable | not_in_session | step_budget | cancelled | awaiting_approval | failed | not_started`, first that applies; dispatched in run order without duplicates) and write `role_dispatch` in `Coordinator::toJson()`
- [x] T008 [US2] Write mode `dispatch` in tests/core_standalone/critic_tools_dispatch_check.cpp: default session, step budget 2, cancelled before run, brief awaiting approval and a not-yet-run session each give 20 of 20 roles once with the expected reasons; planted records (one role removed, one role twice, an unknown role, an unknown reason) fail naming the role

## Phase 4: Polish

- [x] T009 Build mg_core_tests and the studio CLI; regenerate tests/cli/studio/toolsafety/census.golden.json and, if changed, tests/r6/toolsafety/propose_only/propose-only.golden.json with their own write commands; review the diffs touch only the critic's tools (also tests/resources/generated/engineering/rounds/round4/role-toolsets.md through `mg_repo_check role-toolsets-doc write`; the MG-747 check now allows the tool in the critic set only)
- [x] T010 Run the targeted tests: `backlog\.cap_0536\.`, `core\.role_tool`, the tool-safety and critique tests, and the mcp suite; record pass/fail in the report (2026-12-19: 625 targeted cli/mcp/role/critique/catalog/export tests pass after golden regeneration and the test_mcp_role_tools update; product guards 2531, the two governance findings fixed and rerun)

## Dependencies

T001 first; US1 (T002-T005) and US2 (T006-T008) are independent; T009-T010 after both.
Parallel: T002-T004 touch different files from T006-T007.

## Implementation strategy

US1 then US2, one build, then goldens and targeted tests.
