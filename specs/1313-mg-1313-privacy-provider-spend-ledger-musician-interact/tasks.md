# Tasks: What a person sets for the AI roles holds in the run

**Input**: Design documents from `specs/1313-mg-1313-privacy-provider-spend-ledger-musician-interact/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md

**Tests**: asked for by the feature text; the AI is a recording stand-in, no provider is called. Each names the planted fault that must turn it red.

## Phase 1: Setup

- [ ] T001 Record in tests/orchestration/role_run_limits_check.cpp (new, registered as orchestration.role_run_limits in tests/ai_song_flow.cmake) the requests of a run without settings as they are before the change: roles, sizes, hashes

## Phase 2: User Story 1 - A role that is set to offline sends nothing (P1)

**Goal**: "offline" holds. **Independent test**: the first tests below.

- [ ] T002 [US1] Test in tests/orchestration/role_run_limits_check.cpp: lead composer offline: no request carries it; a role with another AI, and one whose AI is unknown: none; without settings the requests of T001
  [planted: the map of role limits ignored in `contextFor`] (FR-001, FR-007)
- [ ] T003 [US1] Test in tests/gui/test_role_tool_option.cpp: "offline" saved in the Role settings form, run started in the Session tab: no request with that role, the plan line names it before the first request [planted: today's
  list, tools switched off only]; settings saved while the run goes on change nothing in it; a role handed over to offline stays offline in a later run (FR-001)
- [ ] T004 [US1] Test in tests/gui/test_ai_song_flow_roles.cpp: the same from "Compose with AI steps", with a role that is set to another model [planted: the model of the connection not handed over, and the role treated as equal]
  (FR-001)
- [ ] T005 [US1] Test in tests/gui/test_role_tool_option.cpp: unreadable settings: no request, a message; all roles offline: no consent question [planted: an error read as "nothing saved"] (FR-003)
- [ ] T005a [US1] Test in tests/gui/test_role_tool_option.cpp and tests/orchestration/role_run_limits_check.cpp: only another model than the saved one: no consent question, no request, both models named [planted: `other_ai` for every
  other AI] (FR-009)
- [ ] T006 [US1] Test in tests/gui/test_role_config_panel.cpp: the line for a role without saved settings, gone after saving, and the line "A new run takes these settings." [planted: the first line left out] (FR-008)
- [ ] T007 [US1] `roleLimits` in include/midigenesis/orchestration/coordinator.h; `runLimitsFor` in src/orchestration/roles/role_configuration.cpp; use in `contextFor` and `fairCallShare` of src/orchestration/coordinator.cpp
- [ ] T008 [US1] Stored settings with error into the panel in src/gui/mainwindow.cpp; kind, address and model of the connection in src/gui/ai_song_flow.cpp; plan line and message in src/gui/composer_session.cpp;
  the line in src/gui/role_config_panel.cpp

## Phase 3: User Story 2 - Requests and length of an answer hold (P1)

**Goal**: both saved numbers work. **Independent test**: orchestration.role_run_limits.

- [ ] T009 [US2] Test in tests/orchestration/role_run_limits_check.cpp: 2 requests and 512 tokens with tool turns and a second review: at most 2 requests, none over 512 [planted: `attachTools` without the role's number]; a
  connection with 1,500 against 2,000: 1,500; 0 requests: none (FR-002)
- [ ] T010 [US2] The limits in `contextFor` and `attachTools` of src/orchestration/coordinator.cpp, through `roleProviderBudget` (FR-002)

## Phase 4: Resume and what is kept (P1)

**Goal**: the settings hold after a stop, and the offline roles stay named. **Independent test**: test_composer_resume_run, test_role_tool_option.

- [ ] T011 [US2] Test in tests/gui/test_composer_resume_run.cpp: a run stopped after 1 of 2 saved requests of a role and resumed with a new window sends at most 1 more for it, though looser settings were saved meanwhile [planted: the field not written; the count starting at 0 on resume] (FR-002, FR-006)
- [ ] T012 [US1] Test in tests/gui/test_role_tool_option.cpp: after the run and after reopening the song the offline role and its reason are named [planted: `offlineRoles` without the roles offline by setting] (FR-006, SC-004)
- [ ] T013 [US2] `role_limits` in the resume record, `stricterLimits`, `offlineRoles` in src/gui/composer_session.cpp and src/orchestration/roles/role_configuration.cpp
- [ ] T014 [US2] Test in tests/gui/test_composer_resume_run.cpp: a resume after every role was set to offline ends offline, asks nothing and sends nothing [planted: MG-4765's refusal not asked for the case] (Edge Cases)

- [ ] T020 [US1] Tests: `answersOfOfflineRolesAreUsed` in tests/gui/test_composer_resume_run.cpp (all offline, with and without a charge; one offline; another model) and the last block of tests/orchestration/role_run_limits_check.cpp
  [planted: an offline role gets no provider in a resumed run; the run done although the answer wasn't read] (FR-010)
- [ ] T021 [US1] Stored answers of offline roles: `contextFor`, `attachTools`, `secondReview` in src/orchestration/coordinator.cpp, `storedOnly` in src/orchestration/durable_role_loops.cpp, `noteStoredRoles`, `tellStoredRoles` and
  `settleResumeRecord` in src/gui/composer_session.cpp (FR-010)
- [ ] T022 [US1] `mg.composer.resume/2` for a record with an offline role, both names read, in src/gui/composer_session.cpp; test `recordWithAnOfflineRoleHasItsOwnName` in tests/gui/test_composer_resume_run.cpp [planted: the old name written] (FR-006)

## Phase 5: Pages and proof

- [ ] T015 docs/guides/ai-composer.md: what the settings do in a run, and what an older program does with the record (FR-008)
- [ ] T016 Run each planted fault once: exactly its own test turns red; name the log
- [ ] T017 Targeted run: the tests of quickstart.md, test_ai_song_flow, test_composer_session, test_composer_session_ext, test_composer_resume_run, test_mg4735_one_count, test_mg4765_resume_model, test_mg4783_crash_says_sent,
  test_run_controls_stop_sends, core.ai_song_flow; name the log
- [ ] T018 The owner has read the new sentences of plan.md (FR-001, FR-003, FR-008, FR-009)
- [ ] T019 When MG-1374 joins: its mark is carried as plan.md says, and the test with 4,096, 1,024 and 8,192 is green (Assumptions)

## Dependencies

T001 first. In each story the tests come before the code. US1 before US2 (same place in the coordinator). Phase 4 needs both. Joining order: MG-4735, MG-4749, MG-1313, MG-1374, MG-4589.

## Implementation strategy

US1, US2 and phase 4 are one correction and join together.
