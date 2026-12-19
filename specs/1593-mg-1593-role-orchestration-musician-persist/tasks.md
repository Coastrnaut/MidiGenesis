# Tasks: Role tool turns and role tools off (MG-1593)

## Phase 1: Foundational

- [X] T001 Add `int toolTurns = orch::kDefaultRoleToolTurns` to StartParams in src/gui/composer_session.h (FR-001)

## Phase 2: User Story 1 and 2 - turns and tools-off arm (P1)

- [X] T002 [US1] `buildToolPolicy()` sets `maxTurnsPerRole = params_.toolTurns` in src/gui/composer_session.cpp (FR-001)
- [X] T003 [US1] Resume record writes `tool_turns`; reading a record without it gives 4 in src/gui/composer_session.cpp (FR-004)
- [X] T004 [US2] After the coordinator is created, add the arm note to its run log in src/gui/composer_session.cpp (FR-003)
- [X] T005 [US1] Panel spin box `sessionToolTurns` (2..8, accessible name "Tool turns per role"), enabled only with tools on, read into params() in src/gui/composer_session.{h,cpp} (FR-006)

## Phase 3: User Story 3 - refused combinations (P1)

- [X] T006 [US3] Refuse the two combinations at the top of `start()`, before any provider is chosen, in src/gui/composer_session.cpp (FR-005)

## Phase 4: Tests

- [X] T007 tests/gui/test_role_tool_option.cpp: mock provider (session consent) tools-off run counts tool definitions and calls per role and reads the arm line; tools-on run with 3 turns reads the policy and the arm line; both refusals send nothing; resume record round trip; registered as `backlog.cap_0217.ac01_port_role_tool_option_main_product` in tests/composer.cmake (SC-001..003)
- [X] T008 Build; run the test plus `test_composer_session` and `test_session_workspace` (owner rule 2026-12-19: only the feature's own tests ran: test_role_tool_option and backlog.cap_0217.ac01_port_role_tool_option_main_product, both passed; test_composer_session and test_session_workspace left to the gate)

## Dependencies

The arm note in the coordinator first; then the composer session settings, refusals and resume record; the panel control; the test and its registration; build and test last. MVP: all tasks (one capability).
