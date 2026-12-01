# Tasks: MG-479 Per-role configuration

**Input**: spec.md, plan.md, data-model.md, contracts/role-configuration.md, research.md
**Tests**: required (test-first, red-phase log).

## Phase 1: Setup

- [X] T001 Register `core.role_configuration` (pass regex "role_configuration_check: OK") in tests/agent_controls.cmake
- [X] T002 [P] Register source S864 (reuse S311) in docs/research/sources.json and docs/research/source-register.md; write docs/round3/research/mg-479-per-role-configuration.md

## Phase 2: Foundational

- [X] T003 Declare the contract in include/midigenesis/orchestration/role_configuration.h with failing stubs in src/orchestration/role_configuration.cpp
- [X] T004 Write tests/core_standalone/role_configuration_check.cpp (registry with a Claude, a remote compatible and a loopback profile; invalid table; consent matrix; save/stale/identical/history; routing JSON, other roles and tasks unchanged; apply plan and apply; missing profile; read-only) and tests/gui/test_role_config_panel.cpp; record the red phase in .autonomy/evidence/MG-479/

## Phase 3: User Story 1 - Save a configuration (P1)

- [X] T005 [US1] Implement JSON codec ("mg.role.config/1"; secret-looking keys refused) and RoleConfigService current/history/all/save (role.config events, subject = the workspace id (events.subject holds 40-character ids), role in the payload, version 1, 2, ...; identical stores nothing; "reason <= 2000 bytes") in src/orchestration/role_configuration.cpp (FR-001, FR-004)

## Phase 4: User Story 2 - Capability validation (P1)

- [X] T006 [US2] Implement previewRoleConfiguration problems: role, offline_only, profile_missing, model, budget ("maxRequests 0..20, maxOutputTokens 0 or 256..32768", offline: 0 and tools off), tools (curated tool set and profile tool use) (FR-002)

## Phase 5: User Story 3 - Consent (P1)

- [X] T007 [US3] Use ai::consentRequired(kind, caps.remote, policy) for the preview's consent requirement and statement; save refuses orch.roleconfig.consent without confirmation and records {required, confirmed} (FR-003)

## Phase 6: User Story 4 - No default surprise and apply (P1)

- [X] T008 [US4] Preview scope statements (this role only; default and other roles unchanged; existing tasks keep their provider until applied) (FR-005, FR-006)
- [X] T009 [US4] Implement planRoleApply (MG-461 previewHandoff) and RoleConfigApplier::apply (validity recheck, MG-461 applyHandoff with consent gate and session budget, call budget on the role's unfinished tasks and role.config.applied event in one transaction) and roleProviderBudget (FR-007)

## Phase 7: Panel and polish

- [X] T010 Implement src/gui/role_config_panel.{h,cpp}: role, provider (model, kind, origin, consent need in words), budgets, tools, reason, preview, Save Alt+S with injectable consent prompt, session choice, Apply Alt+A, status (FR-008)
- [X] T011 [P] Capability map rows in docs/round3/ux/capability-map.md
- [X] T012 Release build, targeted ctest (core.role_configuration, test_role_config_panel, regressions: provider routing, profiles, assignment, consent, agent filters, queue controls), core-only Release build and ctest, research and ux checks; logs and README in .autonomy/evidence/MG-479/ (notes: apply reuses the MG-461 handoff merged on main; per-task request budget recorded for runners, not enforced by an existing dispatcher)

## Dependencies

T001 -> T003 -> T004 -> US1 -> US2 -> US3 -> US4 -> panel.

## Test to requirement map

| Test | Requirements |
|---|---|
| core.role_configuration invalid table | FR-002, SC-001 |
| core.role_configuration consent matrix | FR-003, SC-002 |
| core.role_configuration save/history/stale | FR-001, FR-004 |
| core.role_configuration unchanged routing, roles, tasks | FR-005, SC-003 |
| core.role_configuration apply | FR-007, SC-004 |
| test_role_config_panel | FR-006, FR-008 |

## Optional real validation (not automated, not claimed)

Owner check with a real configured local server or Claude profile (no request is made by this feature).

## Phase 8: Convergence

- [X] T013 Assert in tests/gui/test_role_config_panel.cpp that a panel whose registry lacks the stored profile says it is not configured on this computer and nothing is substituted per spec Edge Cases (partial)
- [X] T014 Assert in tests/gui/test_role_config_panel.cpp that Save is disabled while the shown configuration equals the saved version per US1/AC2 (partial)
