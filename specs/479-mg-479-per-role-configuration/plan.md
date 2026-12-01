# Implementation Plan: MG-479 Per-role configuration

**Branch**: `479-mg-479-per-role-configuration` (worktree branch `worktree-agent-aa2062de963221829`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free module in `mg_core` (`include/midigenesis/orchestration/role_configuration.h`,
`src/orchestration/role_configuration.cpp`). `previewRoleConfiguration(config, current, registry, policy)` validates
role capability (MG-218 role profile, `mayUseProvider`, MG-483 profile present and model equal, MG-361 curated tool set
plus profile tool use, budget ranges), decides consent with the MG-486 rule (`consentRequired(kind, remote, policy)`),
and states the scope ("only this role", "default and other roles unchanged", "existing tasks keep their provider until
applied"). `RoleConfigService` stores versioned configurations as append-only `role.config` events (subject
subject = the workspace id, JSON `mg.role.config/1`, no credentials) after person-only, stale, read-only, validity and consent
checks; identical saves store nothing. `planRoleApply` is the MG-461 `previewHandoff` of the role's tasks to the configured profile (switch or keep, with
the reason, consent need and session budget). `RoleConfigApplier::apply` rechecks validity, then calls the existing
person-only `applyHandoff` (consent gate, MG-485 budget, MG-494 reassignment), then records the task request budget on the role's reassignable tasks (`tasks.call_budget`) and one
`role.config.applied` event in one transaction. The undocked Qt `RoleConfigPanel` offers role, provider (with model,
kind, origin and consent need in words), budget, tools, preview, Save (Alt+S, asks consent through an injectable
prompt) and Apply to a session (Alt+A).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel.

**Primary Dependencies**: role profiles (`findRoleProfile`, `builtinRoleProfiles`), `roleToolNames` (MG-361),
`ProviderProfileRegistry` (MG-483), `consentRequired` (MG-486), `AssignmentService` (MG-360), `SessionService` (MG-359),
workspace store events and task rows.

**Storage**: existing events table (role.config, role.config.applied) and tasks.call_budget; no migration.

**Testing**: `core.role_configuration` (Qt-free): invalid-configuration table (each code, nothing stored), consent
matrix (Claude, remote compatible, loopback exempt/require, offline), save/version/stale/identical/person-only/
read-only, history, routing-table JSON and other roles unchanged, tasks unchanged after save, apply plan oracle, apply
changes exactly the plan (assignment versions, call budgets, event), missing profile refuses apply, no attempts/revisions.
`test_role_config_panel` (offscreen): names, keyboard, consent prompt declined stores nothing, accepted stores,
apply.

**Constraints**: Qt-free core, no network, person only, offline default.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass. |
| III Safe optional integrations (consent, no hidden fallback, offline default) | Pass: consent rule reused, missing profile never substituted. |
| V Test-first | Pass. |
| VII Provenance/privacy | Pass: profile references only; S864 registered, S311 reused. |
| Studio 2.0 (person approvals, provider per role, no surprise) | Pass: apply is explicit and person-only. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/role_configuration.h, src/orchestration/role_configuration.cpp
src/gui/role_config_panel.{h,cpp}
tests/core_standalone/role_configuration_check.cpp, tests/agent_controls.cmake, tests/gui/test_role_config_panel.cpp
docs/round3/research/mg-479-per-role-configuration.md, docs/research/*, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

Save: one write transaction (re-read the role's events inside it, check version, append). Apply: one reassign
transaction per changing task (existing path, each durable and person-only), then one transaction for call budgets and
the applied event; a failure part-way reports the tasks already reassigned (each is a complete, valid assignment
version). UI thread only.

## Complexity Tracking

Apply is not a single transaction because the existing handoff owns its own transactions; reusing it is preferred over
duplicating its checks (justified: each step leaves valid durable state and is reported).
