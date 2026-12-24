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
- [ ] T006 [US1] Test in tests/gui/test_role_config_panel.cpp: the line for a role without saved settings, gone after saving, and the line "A new run takes these settings." [planted: the first line left out] (FR-008)
- [ ] T007 [US1] `roleLimits` in include/midigenesis/orchestration/coordinator.h; `runLimitsFor` in src/orchestration/roles/role_configuration.cpp; use in `contextFor` and `fairCallShare` of src/orchestration/coordinator.cpp
- [ ] T008 [US1] Stored settings with error into the panel in src/gui/mainwindow.cpp; kind, address and model of the connection in src/gui/ai_song_flow.cpp; plan line and message in src/gui/composer_session.cpp;
  the line in src/gui/role_config_panel.cpp

## Phase 3: User Story 2 - Requests and length of an answer hold (P1)

**Goal**: both saved numbers work. **Independent test**: orchestration.role_run_limits.

- [ ] T009 [US2] Test in tests/orchestration/role_run_limits_check.cpp: 2 requests and 512 tokens with tool turns and a second review: at most 2 requests, none over 512 [planted: `attachTools` without the role's number]; a
  connection with 1,500 against 2,000: 1,500; 0 requests: none (FR-002)
- [ ] T010 [US2] The limits in `contextFor` and `attachTools` of src/orchestration/coordinator.cpp, through `roleProviderBudget` (FR-002)

## Phase 4: User Story 3 - The total of a run can be set, and its end is told (P2)

**Goal**: the run limit is the person's. **Independent test**: the window tests below.

- [ ] T011 [US3] Test in tests/gui/test_role_tool_option.cpp: 20,000 typed: the sum stays below it in 32 calls and the usage line shows it; 0: nothing sent, said before the start [planted: the field not handed to the run]
  (FR-004)
- [ ] T012 [US3] Test in tests/gui/test_ai_song_flow_roles.cpp: the field and its number in the message; a small limit: the status names each role that ran offline because of it; a large one: no such sentence [planted: only the
  first role named] (FR-004, FR-005)
- [ ] T013 [US3] Test in tests/gui/test_role_tool_option.cpp: a stopped run resumed with a new window keeps limit and role settings, though other settings were saved meanwhile; a record without the fields: 8,192 and none
  [planted: the fields not written] (FR-006)
- [ ] T014 [US3] The field in src/gui/composer_session.cpp and src/gui/ai_song_flow.cpp; the list of roles in src/orchestration/coordinator.cpp; the two fields of data-model.md in the resume record (output_tokens 0 to 65,536; requests 0
  to 20; output_tokens of a role 0 or 256 to 32,768)

## Phase 5: Pages and proof

- [ ] T015 docs/guides/ai-composer.md (Role settings, "Compose with AI steps", Session tab) and docs/guides/quickstart.md (budget usage): what the settings do in a run, the run limit, what an older program does with the record (FR-008)
- [ ] T016 Run each planted fault once: exactly its own test turns red
- [ ] T017 Targeted run: the tests of quickstart.md, test_ai_song_flow, test_composer_session, test_composer_session_ext, core.ai_song_flow, the accessibility checks of the two windows, the documentation checks of docs/guides

## Dependencies

T001 first. In each story the tests come before the code. US1 before US2 (same place in the coordinator). US3 needs US1 for the resume record only.

## Implementation strategy

US1 and US2 together are the correction and can be merged alone. US3 is an addition.
