# MG-479 Per-role configuration - evidence (worktree agent, not a gate record)

Spec Kit: specs/479-mg-479-per-role-configuration (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
Converge appended T013 (panel names a stored profile that is not configured on this computer) and T014 (Save disabled
for an unchanged configuration); both done.

Design change during implement (recorded in spec, plan, contract and tasks): main gained the MG-461 provider handoff
while this feature was specified, so applying a role configuration to a session reuses it (preview of every task,
consent gate for any provider target, MG-485 session budget, MG-494 reassignment) instead of a second reassignment
path. Role configuration events use the workspace id as subject (events.subject holds 40-character ids on SQLite).

| Log | What it shows |
|---|---|
| configure.log | `cmake --preset windows-msvc` exit 0 (after merging main) |
| red-phase-build.log, red-phase.log | build with stub definitions; `core.role_configuration` and `test_role_config_panel` FAIL; source revision on the first line of red-phase.log |
| build-release.log, ctest-release-targeted.log | implementation, /W4 /WX clean (first runs found the secret-key filter rejecting `maxOutputTokens` and a form mnemonic Alt+S clashing with the Save shortcut; both fixed) |
| build-release-regression.log, ctest-release-regression.log | 8/8: MG-479, provider handoff, role routing, provider profile store, consent policy, MG-477 and MG-478 checks |
| build-release-converge.log, ctest-release-converge.log | after converge (2/2); invalid table 12 of 12 refused with their codes |
| core-configure.log, core-build-release.log, ctest-core-release.log, core-build-release-converge.log, ctest-core-release-converge.log | Qt-free core preset (Release) |
| research-check.log | S864 registered; S311 reused |
| ux-capability-check.log | capability map: 0 orphans, 0 stale, 0 defects |

Limitations: the per-task request budget is recorded on applied tasks (tasks.call_budget) and exposed as a
ProviderBudget for role runners; existing dispatch paths enforce the MG-485 session and role budgets. Provider profiles
in the tests are descriptions only: no provider was contacted (no Claude, no LM Studio).

Not run / not claimed: Debug build, full suites, any provider, any screen-reader session (automation only), human
walkthrough. Logs: local user-profile paths replaced by `<user-profile>/`.
