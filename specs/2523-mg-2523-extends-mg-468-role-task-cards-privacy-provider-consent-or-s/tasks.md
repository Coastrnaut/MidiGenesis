# Tasks: MG-2523 Provider profile name on role task cards (extends MG-468)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/task-card-profile.md

**Feature test regex**: `^(backlog\.r8_250\.ac01|core\.agentviz_task_cards|test_role_task_cards_panel|test_role_views_dock)$`

**Planted faults** (research.md R4):
- Q1 provider line built without the name although profiles are given (MG-468 reverted) -> `backlog.r8_250.ac01` fails.
- Q2 a secret-like label ("sk-ant-...") is shown -> ac01 fails.
- Q3 a name is guessed for an id not in the registry -> ac01 fails.
- Q4 card text changes when no registry is passed -> ac01 and `core.agentviz_task_cards` fail.

Tests are requested (FR-008).

## Phase 1: Setup

- [X] T001 Add to `TaskCard` in `include/midigenesis/orchestration/role_task_cards.h`: `std::optional<std::string> profileName` ("label, or \"<kind>, model <model>\", cut to 60 chars with an ellipsis") and `std::optional<bool> profileConfigured`; add a last argument `const ai::ProviderProfileRegistry* profiles = nullptr` to `buildTaskCard` and `roleTaskCardsFor` (reader tick01, 2026-12-24: include/midigenesis/orchestration/role_task_cards.h:67-68, :90, :101)

## Phase 2: User Story 1 - Card names the profile (P1)

- [X] T002 [US1] In `src/orchestration/roles/role_task_cards.cpp` (provider text at line 105): when `profiles` is set and the task is not offline, look up `profiles->find(id)`; found -> name = label unless `ai::redactText` alters it, else "<kind>, model <model>"; providerText "<name> (<kind>, model <model>), profile <id>"; not found -> "profile <id> is not configured on this computer", `profileConfigured=false` (reader tick01, 2026-12-24: src/orchestration/roles/role_task_cards.cpp:46-62; backlog.r8_250.ac01 Passed)
- [X] T003 [US1] (gate 29 on 25f1369be9, .autonomy/evidence/MG-1807/20261230T185651Z/test-product.log: backlog.r8_250.ac01 no. 5779 Passed) Write `tests/core_standalone/task_card_profile_name_check.cpp`: labelled, unlabelled, unknown, offline, secret-like and 80-character labels (the 80-character label shows its first 60 characters followed by "..."); recorded model differing from configured model; prints `task_card_profile_name_check: OK`; Q1-Q3 as sub-cases

## Phase 3: User Story 2 - Unchanged without profiles (P1)

- [X] T004 [US2] Extend `tests/core_standalone/task_card_profile_name_check.cpp`: without a registry every `lines()` entry equals the MG-468 output of the same session (Q4) (reader tick01, 2026-12-24: task_card_profile_name_check.cpp:73-80; backlog.r8_250.ac01 Passed)

## Phase 4: The task-card screen (FR-011)

- [X] T007 [US1] `RoleTaskCardsPanel::setProfileSource`, given by `RoleViewsHost` and `StudioShell` with the live profiles; `tests/gui/test_role_task_cards_panel.cpp` shows the MG-468 card without a source, "not configured" before the profile exists and the name after a refresh (reader tick01, 2026-12-24: role_task_cards_panel.cpp:82, role_views_host.cpp:64, :121, studio_shell.cpp:1097; test_role_task_cards_panel Passed)

## Phase 5: Polish

- [X] T005 Register in `tests/agentviz.cmake`: `mg_test_program(mg_core_tests task_card_profile_name_check core_standalone/task_card_profile_name_check.cpp)`, link mg_core, `add_test(NAME backlog.r8_250.ac01 ...)` with `PASS_REGULAR_EXPRESSION "task_card_profile_name_check: OK"` (reader tick01, 2026-12-24: tests/agentviz.cmake:18-22; backlog.r8_250.ac01 Passed)
- [X] T006 Run the feature regex through the test token; add a `core-step-dropped-tests.tsv` row only if the core filter drops the test (reader PL, 2026-12-24: plant log spec-handover/MG-2523-plants-run-2026-12-24/baseline-f50267de.log: the feature regex, 4 of 4 passed)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T007 -> T005 -> T006. No split.

## Implementation Strategy

One small increment (about 1 hour): US1 and US2 together.

## Gate 4c review (2026-12-25)

- T003 stays open, and the test disagrees with the spec: task_card_profile_name_check.cpp:57 expects 59 characters plus ' ...' where FR-006 and T003 say the first 60 characters followed by '...', and the file has no case for a recorded model that differs from the configured one. backlog.r8_250.ac01 passed in gate 4c.

Note 2026-12-30: T003 is written, the two missing cases included: a recorded model that differs from the configured one, and 80 characters
cut inside a word. The reading of the 60-character case above was wrong: the label is 59 letters, a blank, then more, so its first 60
characters end with the blank, and "59 letters, blank, ..." is what FR-006 asks. Not run; the box waits for the log of the gate.
