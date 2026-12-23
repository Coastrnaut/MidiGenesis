---
description: "Task list for MG-3013 Staged change roles and unfinished roles"
---

# Tasks: MG-3013 Staged change roles and unfinished roles

**Input**: specs/3013-mg-3013-cap-provenance-audit-proposal-screen-eng/ (spec.md, plan.md, research.md, data-model.md, contracts/role-lines.md)
**Tests**: required; written first. Offline only: the coordinator runs with no provider; no mock counts as a real model.

**Feature CTest regex**: `^(core\.role_completion|core\.workspace_session_record_standalone|backlog\.cap_3013\..*)$`

Tests:
- `core.role_completion` (new mg_core_tests program tests/core_standalone/role_completion_check.cpp, PASS "role_completion_check: OK")
- `core.workspace_session_record_standalone` (extended)
- `backlog.cap_3013.ac01_role_cells` (mg_studio_tests test_composer_session roleCells), `backlog.cap_3013.ac01_inbox_role_cells` (test_approval_inbox_panel emptyRoleCell), `backlog.cap_3013.ac01_detail_role` (test_proposal_detail_panel emptyRole), `backlog.cap_3013.ac01_roles_line` (test_composer_session rolesLine), `backlog.cap_3013.ac01_flow_roles_line` (test_ai_song_flow rolesLine)

**Planted faults** (each must fail a named test):
- PF-1: a budget-skipped role stored as "done" (core.role_completion, ac01_roles_line).
- PF-2: the status says "Session completed" with no roles line while a role is unfinished (ac01_roles_line, ac01_flow_roles_line).
- PF-3: a restored proposal with an empty role shows a blank role cell (ac01_role_cells, ac01_inbox_role_cells, ac01_detail_role).
- PF-4: a cut-off role listed as finished (core.role_completion).
- PF-5: a fully finished session record gains a "reason" key (byte change) (core.workspace_session_record_standalone).

## Phase 1: Setup

- [X] T001 Read src/gui/composer_session.cpp:600-720, src/gui/ai_song_flow.cpp:540-565, src/gui/approval_inbox_panel.cpp:138-175, src/gui/proposal_detail_panel.cpp:80-95, include/midigenesis/orchestration/coordinator.h:165-240, src/orchestration/coordinator.cpp (roleOutcomeOf), include/midigenesis/workspace/session_record.h, src/workspace/session_record.cpp, tests/core_standalone/workspace_session_record_check.cpp and tests/workspace_bridges.cmake:30-34; no change

## Phase 2: Foundational (Qt-free)

- [X] T002 Write tests/core_standalone/role_completion_check.cpp: role order {form_architect, bass_specialist, drum_specialist}; cases: all started and full -> "All roles finished."; drum_specialist in skippedRoles -> unfinished step_budget (PF-1); cancelled with bass and drum not started -> not_started x2; bass last outcome truncatedResponses 1 -> answer_cut_off (PF-4), earlier truncated outcome replaced by a full one -> finished; a role that proposed nothing -> finished; a fallback outcome -> finished; empty role order -> no roles line; roleCellText("", milestone) = "person", roleCellText("", patch) = "role not recorded". Register in tests/workspace_bridges.cmake beside the session record check: `mg_test_program(mg_core_tests role_completion_core_check core_standalone/role_completion_check.cpp)`, link mg_core, `add_test(NAME core.role_completion COMMAND mg_core_tests role_completion_core_check)` with PASS_REGULAR_EXPRESSION "role_completion_check: OK"
- [X] T003 Extend tests/core_standalone/workspace_session_record_check.cpp: a task with reason "step_budget" round-trips; a task object with no "reason" loads with an empty reason; a record with only finished tasks serialises byte-identical to a literal JSON string copied into the test from today's sessionRecordToJson output before T005 lands (PF-5); a reason over 32 bytes fails ws.session.field Done 2026-12-22 with one change: no program of the base build fb5dd0b012 writes an mg.composer.session/1 record (only the studio composer session does, through a run), and the branch rule forbids a literal from the new code, so PF-5 is held by the base task format instead: a finished record has no "reason" and its tasks dump exactly as {"role":...,"status":...}.
- [X] T004 Add to include/midigenesis/orchestration/coordinator.h (after roleOutcomeToJson, line 183) and src/orchestration/coordinator.cpp: `struct RoleCompletion { std::string role; bool finished = true; std::string reason; }`, `std::vector<RoleCompletion> roleCompletions(const std::vector<std::string>& roleOrder, const SessionUsage& usage, const std::vector<RoleOutcome>& outcomes, SessionStatus status)` (rules in data-model.md, run order), `std::string roleCompletionText(const std::vector<RoleCompletion>&)` (wording in contracts/role-lines.md; "" for an empty list), `std::string roleCellText(const std::string& role, bool milestone)`
- [X] T005 Add `std::string reason;` to ws::SessionTask (include/midigenesis/workspace/session_record.h:31) and in src/workspace/session_record.cpp write `o["reason"]` only when non-empty and read it with `text(t, "reason", st.reason, 32)`

## Phase 3: User Story 1 - Every staged change names its role (P1) - split 3013a

**Independent test**: `backlog.cap_3013.ac01_role_cells`, `ac01_inbox_role_cells`, `ac01_detail_role`

- [X] T006 [P] [US1] Tests: in tests/gui/test_composer_session.cpp slot roleCells (restored record with proposals from bass_specialist, drum_specialist and one with role "": every row's role cell non-empty, the empty one "role not recorded", still approvable; role in accessible text); tests/gui/test_approval_inbox_panel.cpp slot emptyRoleCell (a patch with empty role and a milestone: "role not recorded" / "person"); tests/gui/test_proposal_detail_panel.cpp slot emptyRole (header contains "role not recorded"). Register the three as backlog.cap_3013.ac01_role_cells / ac01_inbox_role_cells / ac01_detail_role in tests/qt/CMakeLists.txt (offscreen ENVIRONMENT, TIMEOUT 300) Done; the role cell is also checked through the accessible table interface (what a screen reader reads).
- [X] T007 [US1] Use orch::roleCellText in src/gui/composer_session.cpp proposalRows (both branches, lines 665 and 673), src/gui/approval_inbox_panel.cpp (lines 153 and 168, milestone = InboxItemKind::Milestone) and src/gui/proposal_detail_panel.cpp:89; put the role cell text in each row's Qt::AccessibleTextRole where the row sets one

## Phase 4: User Story 2 - Unfinished roles shown apart from the song (P1) - split 3013b

**Independent test**: `core.role_completion`, `backlog.cap_3013.ac01_roles_line`, `ac01_flow_roles_line`

- [X] T008 [P] [US2] Tests: tests/gui/test_composer_session.cpp slot rolesLine (offline session from a plan with maxSteps set so one role is skipped: status has the song line and then "Not finished: <role> (skipped: the step budget ran out)."; the saved record's task for that role is status "skipped", reason "step_budget"; reopening shows the same, and a restored record whose tasks have no reason shows its stored statuses with no reason text (FR-006); a full run shows "All roles finished."; PF-1, PF-2); tests/gui/test_ai_song_flow.cpp slot rolesLine (final status keeps the roles line as its own sentence; PF-2). Register as backlog.cap_3013.ac01_roles_line and ac01_flow_roles_line in tests/qt/CMakeLists.txt Done; the flow part is a check inside the existing journey slot (registered as backlog.cap_3013.ac01_flow_roles_line -> test_ai_song_flow journey), since that slot is the flow run.
- [X] T009 [US2] In src/gui/composer_session.cpp finishRefresh (632-650): for Completed, BudgetExhausted, Cancelled and Failed append `" " + roleCompletionText(roleCompletions(c.roleOrder(), c.usage(), c.roleOutcomes(), c.status()))` when non-empty
- [X] T010 [US2] In src/gui/composer_session.cpp buildRecord (690-703): for a non-running, non-awaiting session use roleCompletions: step_budget / not_started -> status "skipped" with the reason; answer_cut_off -> "done" with the reason; finished -> today's status with no reason (PF-5 keeps bytes)
- [X] T011 [US2] In src/gui/ai_song_flow.cpp composerUpdated (545-560): add the roles line from the coordinator as its own sentence after the step 5 sentence; keep "Staged per role" and the not-run specialists sentences unchanged
- [X] T012 [US2] In the restored path (composer_session.cpp, the record view) show a stored task reason in words next to the stored status; a record with no reasons shows as before

## Phase 5: Polish

- [X] T013 Add rows for new tests dropped by the gate core filter to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted), if the filter drops them Checked 2026-12-22: the core filter keeps core.* names and the list has no core.* row, so core.role_completion needs no row; the backlog.cap_3013.* tests are Qt tests of the full build.
- [ ] T014 Run the feature CTest regex plus `^(test_composer_session|test_approval_inbox_panel|test_proposal_detail_panel|test_ai_song_flow|gui\..*approval_inbox.*)$` through the test token; record results in quickstart.md Pending: the lead's rule of 2026-12-22 evening allows no build or test run in the slot; the branch goes to one combined build (a77082abc298e8674).

## Dependencies

- T002-T005 before T007-T012; T006 before T007; T008 before T009-T012.
- 3013a (T006-T007) and 3013b (T008-T012) share only composer_session.cpp (different functions); land 3013a first.

## Parallel examples

- T002 and T003 (different test files); T006 and T008 (test files only).

## Implementation strategy

MVP = Phase 2 + 3013b (the misleading "completed"), then 3013a. About 3 h; split as proposed.

## Phase 6: Convergence

- [X] T015 Add a composer-session run with a mock provider that answers at the output limit (StopReason::MaxTokens) and check that the status names the cut-off role as "answer cut off" and never says "All roles finished." in tests/gui/test_composer_session.cpp per US2/AC3, FR-008 (partial) Done 2026-12-22: cutOffRole (backlog.cap_3013.ac01_cut_off); the cut-off role is found from the recorded outcomes, so the test does not depend on which role made the call.
- [X] T016 Check in tests/gui/test_composer_session.cpp rejectAndCancel that a cancelled session never says "All roles finished." and that every role named in its roles line is "not started" per US2/AC4, FR-008 (partial) Done 2026-12-22 in rejectAndCancel.

## Convergence table (read 2026-12-22, not yet run: the slot may not build or test now)

| Item | Where it is met | Test | Gap |
|------|-----------------|------|-----|
| FR-001 role in every row; "role not recorded" / "person" | coordinator.cpp roleCellText; composer_session.cpp proposalRows; approval_inbox_panel.cpp; proposal_detail_panel.cpp | roleCells, emptyRoleCell, emptyRole | run pending |
| FR-002 role in accessible text | approval_inbox_panel.cpp spoken " Role: <cell>."; table cell names | roleCells (QAccessible), emptyRoleCell | run pending |
| FR-003 unfinished rule (budget, not started, cut off) | coordinator.cpp roleCompletions (:581-605) | core.role_completion; rolesLine; cutOffRole; rejectAndCancel | run pending |
| FR-004 song line, then roles line | composer_session.cpp finishRefresh | rolesLine, cutOffRole | run pending |
| FR-005 stored state and reason | composer_session.cpp buildRecord; session_record.cpp "reason" | rolesLine (saved record); workspace_session_record_check checkTaskReasons | run pending |
| FR-006 old record loads as before | session_record.cpp reads reason only when present | checkTaskReasons (old record); rolesLine (old record) | run pending |
| FR-007 AI song flow keeps both lines | ai_song_flow.cpp composerUpdated | test_ai_song_flow journey (backlog.cap_3013.ac01_flow_roles_line) | run pending |
| FR-008 planted runs | budget skip (rolesLine), cut off (cutOffRole), cancelled (rejectAndCancel), empty role (roleCells) | the six backlog.cap_3013.* tests + core.role_completion | run pending |
| FR-009 no provider, no spend | offline coordinator or MockRemote (isMock) only | all of the above | none |
| SC-001 0 blank role cells | as FR-001 | roleCells, emptyRoleCell, emptyRole | run pending |
| SC-002 skipped role listed and stored | as FR-004/FR-005 | rolesLine | run pending |
| SC-003 finished record unchanged | "reason" written only when non-empty; the task format of the base checked without a literal (no base program writes the record, tasks.md T003) | checkTaskReasons | run pending |
| SC-004 each planted fault fails a named test | as FR-008 | as FR-008 | run pending |
