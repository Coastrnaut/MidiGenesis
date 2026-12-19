# Tasks: Every role profile can be chosen and act in the AI song flow (MG-1589)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/session-roles.md, quickstart.md

## Phase 1: Foundational (coordinator)

- [X] T001 Add an `optIn` flag to the runnable table and the five roles (proposal stage, after `music_theorist`) in src/orchestration/coordinator.cpp; `defaultSessionRoles()` skips opt-in roles (FR-001, FR-004)
- [X] T002 `validateSessionConfig` accepts `coordinator`; `sessionRoleOrder` drops it from the steps; the coordinator logs its note "coordinating: <roles>; budgets steps N, provider calls N, proposals N" once when listed, in src/orchestration/coordinator.cpp and include/midigenesis/orchestration/coordinator.h (FR-003)
- [X] T003 `runRole` runs `reviewHarmonyPlan`, `analysePercussion`, `analyseCounterpoint`, `analyseExpression`, `analyseGenre` for the five roles, logs their findings, or a note "no finding" / the review's error, in src/orchestration/coordinator.cpp (FR-002)

## Phase 2: User Story 2 - every role acts (P1)

- [X] T004 [US2] `AiSongRoleChoice`, `aiSongRoleChoices()` (20 entries, `defaultOn` = in `aiSongSessionRoles()`, `alwaysOn` = `reviewer`, `coordinator`) and `aiSongRolesFor(set)` (ordered by coordinator run order, `coordinator` kept when listed, `orch.roles.empty` when no role other than `reviewer`/`coordinator`) in include/midigenesis/orchestration/specialist_stage.h and src/orchestration/specialists/specialist_stage.cpp
- [X] T005 [US2] Qt-free check tests/core_standalone/all_roles_song_flow_check.cpp: 20 choices; defaults equal `aiSongSessionRoles()`; for each of the 20 roles an offline session on a fixture plan with that role (plus a brief for `lead_composer`, the critic for `revision_specialist`) validates and its run log holds an entry by that role; default session order unchanged; registered as `backlog.cap_0214.ac02_all_20_roles_in_song_flow` in tests/ai_song_flow.cmake (SC-001, SC-002)

## Phase 3: User Story 1 - choosing roles in the flow (P1)

- [X] T006 [US1] `StartParams::leadBrief` in src/gui/composer_session.{h,cpp}: plan-text runs that list `lead_composer` start with a brief of the plan's genre and length in seconds (FR-006)
- [X] T007 [US1] `AiSongFlow::setChosenRoles/chosenRoles` (reset to defaults at each new proposal) and approval through `aiSongRolesFor` plus `validateSessionConfig`, refusing with the reason and starting nothing; panel row of 20 checkboxes `roleChoice_<id>` with accessible names (title and on/off), `reviewer`/`coordinator` checked and disabled, in src/gui/ai_song_flow.{h,cpp} (FR-005, FR-007)
- [X] T008 [US1] Offscreen test tests/gui/test_ai_song_flow_roles.cpp: 20 choices with defaults; switch on percussion, off melody, approve offline: the session role order follows; empty choice refused; RESOURCE_LOCK qt-offscreen in tests/ai_song_flow.cmake

## Phase 4: Polish

- [X] T009 Update role catalog expectations (16 -> 19 runnable) in the existing role catalog tests if any assert the count (FR-008, SC-003)
- [X] T010 Build Release; run the quickstart tests and the orchestration, AI song flow and role catalog areas (owner rule 2026-12-19: only the feature's own tests ran: backlog.cap_0214.ac02_all_20_roles_in_song_flow, test_ai_song_flow_roles, core.agentviz_role_catalog, test_role_catalog_panel, test_role_views_dock, all passed; wider areas left to the gate)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005; T006, T007 after T004; T008 after T007; T009, T010 last.
