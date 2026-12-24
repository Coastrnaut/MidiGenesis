# Tasks: No AI request with a marked song (MG-4338)

**Input**: Design documents from `specs/4338-mg-4338-private-gate/` and the shared contracts of `specs/4303-mg-4303-private-marks/`

**Tests**: required and written first. "PF": the patch `planted-4303-*.patch` that must make exactly this test fail; its log is named beside the tick.

## Phase 1: Foundation

- [ ] T001 Test `private.gate.rule` in `tests/core_standalone/private_gate_check.cpp`: nothing said, no song, no source, unreadable, any mark, no marks, changed; PF: a missing statement passes
- [ ] T002 Statement of content in `include/midigenesis/ai/provider.h`; rule, source and layer in `include/midigenesis/ai/private_gate.h` and `src/ai/consent/private_gate.cpp`

## Phase 2: User Story 1 - a marked song never reaches an AI (P1)

**Independent test**: `ctest -R "^private\.(gate|route)"`

- [ ] T003 [P] [US1] Tests `private.route.r1_ask`, `r1_edit`, `r2_cli` in `tests/gui/test_private_routes.cpp` with recording stand-ins; one PF each
- [ ] T004 [P] [US1] Tests `private.route.r3_create`, `r4_compose`, `r5_generate`, `r6_region` in `tests/gui/test_private_routes.cpp`; one PF each
- [ ] T005 [P] [US1] Tests `private.route.r7_roles_text`, `r7_role_tools` in `tests/core_standalone/private_roles_check.cpp`; PF: the coordinator says "no song"
- [ ] T006 [P] [US1] Tests `private.route.r8_critique`, `r9_plan_file` in `tests/cli/studio/private_routes_cli_check.cpp`; one PF each
- [ ] T007 [P] [US1] Tests `private.route.r10_batch`, `r11_check`, `private.route.unknown` in `tests/qt/test_private_gate.cpp`; `unknown` goes through every place that can send; PF: the factory leaves the layer out
- [ ] T008 [US1] The two layers and the statement of `complete()` in `src/qt/provider_factory.cpp` and `include/midigenesis/qt/provider_factory.h`; batch rule in `src/ai/provider/batch_send.cpp`
- [ ] T009 [US1] R1 and R2: `src/ai/verbs.cpp`, `src/ai/api_verb_route.cpp`, `src/gui/api_verb_transport.cpp`, `src/qt/cli_studio_route.cpp`, `src/gui/cli_send_preview.cpp`
- [ ] T010 [US1] R3 to R6: `src/gui/ai_connection.cpp`, `src/gui/ai_song_flow.cpp`, `src/gui/mainwindow.cpp`, `src/gui/context_action_dialog.cpp`
- [ ] T011 [US1] R7: `src/orchestration/coordinator.cpp`, `critique_iteration.cpp`, `full_song_workflow.cpp`, `roles/role.cpp`, `src/ai/provider/toolloop.cpp`
- [ ] T012 [US1] R8 and R9: `src/orchestration/independent_critic.cpp`, `src/cli_ws/studio_host.cpp`, `src/cli/studio/studio_critique.cpp`, `studio_critique_s5a.cpp`, `src/mcp/studio/studio_roles.cpp`
- [ ] T013 [US1] R10 and R11 say "no song": `src/ai/factory/factory_run.cpp`, `src/qt/factory_cli_route.cpp`, `src/gui/provider_studio.cpp`, `src/gui/panels.cpp`
- [ ] T014 [US1] Existing tests and test tools that build a chain say what they send (list: `git grep -l ProviderChainOptions tests`)

## Phase 3: User Story 2 - a mark set in between counts (P1)

- [ ] T015 [P] [US2] Tests `private.gate.saved`, `private.gate.running`, `private.gate.retry`, `private.gate.other_song` in `tests/qt/test_private_gate.cpp`; PF: the marks are read once at the start; PF: the second check is missing
- [ ] T016 [US2] Sources that read the marks anew: a workspace song through its own connection, a song file through a safe copy, in `src/workspace/service.cpp`, `src/gui/document.cpp`

## Phase 4: User Story 3 - a refusal costs nothing (P2)

- [ ] T017 [P] [US3] Test `private.gate.no_fallback` in `tests/qt/test_private_gate.cpp`: no consent question, no cost, no other provider; PF: the refusal counts as a provider failure
- [ ] T018 [US3] Kind of failure "refused by a rule" in every place that asks whether something was sent

## Phase 5: Closing

- [ ] T019 Run the tests of this folder, all provider tests and the request-text tests of songs without marks; name the logs here
- [ ] T020 Apply each PF, run, name log and line here
- [ ] T021 Converge: FR and SC with file and line or test

**Dependencies**: MG-4303 first; T001 to T008 before the rest; T009 to T013 in any order.

## Coverage

| Item | Tasks | Test |
|---|---|---|
| FR-001, FR-003 | T001, T002, T008 | `private.gate.rule`, `private.route.unknown` |
| FR-002, SC-002 | T007, T008 | `private.route.unknown`, `private.gate.retry` |
| FR-004, SC-001 | T009 to T012 | `private.route.r1_ask` to `r9_plan_file` |
| FR-005 | T017, T018 | `private.gate.no_fallback` |
| FR-006 | T015, T016 | `private.gate.saved`, `running`, `retry`, `other_song` |
| FR-007, SC-003 | T019 | "no marks" part of each route test and the existing request-text tests |
| FR-008 | T002 | `private.gate.rule` |
| SC-004 | T020 | logs |

## Phase 6: Convergence

- [ ] T022 Add a test that, for a song without marks and for a request without song content, the request text and its fingerprint are the same byte for byte with and without the statement of content, on the API, Claude Code and local routes, per FR-001, FR-007 and SC-003 (partial)
