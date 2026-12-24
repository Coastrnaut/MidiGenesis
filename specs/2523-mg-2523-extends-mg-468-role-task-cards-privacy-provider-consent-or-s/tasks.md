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

- [ ] T001 Add to `TaskCard` in `include/midigenesis/orchestration/role_task_cards.h`: `std::optional<std::string> profileName` ("label, or \"<kind>, model <model>\", cut to 60 chars with an ellipsis") and `std::optional<bool> profileConfigured`; add a last argument `const ai::ProviderProfileRegistry* profiles = nullptr` to `buildTaskCard` and `roleTaskCardsFor`

## Phase 2: User Story 1 - Card names the profile (P1)

- [ ] T002 [US1] In `src/orchestration/roles/role_task_cards.cpp` (provider text at line 105): when `profiles` is set and the task is not offline, look up `profiles->find(id)`; found -> name = label unless `ai::redactText` alters it, else "<kind>, model <model>"; providerText "<name> (<kind>, model <model>), profile <id>"; not found -> "profile <id> is not configured on this computer", `profileConfigured=false`
- [ ] T003 [US1] Write `tests/core_standalone/task_card_profile_name_check.cpp`: labelled, unlabelled, unknown, offline, secret-like and 80-character labels (the 80-character label shows its first 60 characters followed by "..."); recorded model differing from configured model; prints `task_card_profile_name_check: OK`; Q1-Q3 as sub-cases

## Phase 3: User Story 2 - Unchanged without profiles (P1)

- [ ] T004 [US2] Extend `tests/core_standalone/task_card_profile_name_check.cpp`: without a registry every `lines()` entry equals the MG-468 output of the same session (Q4)

## Phase 4: The task-card screen (FR-011)

- [ ] T007 [US1] `RoleTaskCardsPanel::setProfileSource`, given by `RoleViewsHost` and `StudioShell` with the live profiles; `tests/gui/test_role_task_cards_panel.cpp` shows the MG-468 card without a source, "not configured" before the profile exists and the name after a refresh

## Phase 5: Polish

- [ ] T005 Register in `tests/agentviz.cmake`: `mg_test_program(mg_core_tests task_card_profile_name_check core_standalone/task_card_profile_name_check.cpp)`, link mg_core, `add_test(NAME backlog.r8_250.ac01 ...)` with `PASS_REGULAR_EXPRESSION "task_card_profile_name_check: OK"`
- [X] T006 Run the feature regex through the test token; add a `core-step-dropped-tests.tsv` row only if the core filter drops the test (reader PL, 2026-12-24: plant log spec-handover/MG-2523-plants-run-2026-12-24/baseline-f50267de.log: the feature regex, 4 of 4 passed)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T007 -> T005 -> T006. No split.

## Implementation Strategy

One small increment (about 1 hour): US1 and US2 together.
