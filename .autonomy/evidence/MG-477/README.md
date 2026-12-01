# MG-477 Agent filters - evidence (worktree agent, not a gate record)

Spec Kit: specs/477-mg-477-agent-filters (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
Converge appended T012 (read-only store gives identical records and counts, writes nothing) and T013 (panel names an
unconfigured provider profile); both done.

| Log | What it shows |
|---|---|
| configure.log | `cmake --preset windows-msvc` exit 0 |
| red-phase-build.log, red-phase.log | build with stub definitions; `core.agent_filters` and `test_agent_filters_panel` FAIL; source revision on the first line of red-phase.log (the first red attempt failed to compile because the test lacked an include; fixed before the recorded run) |
| build-release.log | Release build of the two targets with the implementation, /W4 /WX clean |
| ctest-release-targeted.log | the two MG-477 tests |
| build-release-regression.log, ctest-release-regression.log | 7/7: MG-477 tests plus approval inbox (core and panel), session service, task assignment, role routing |
| build-release-converge.log, ctest-release-converge.log | after converge tasks (2/2); oracle 310 filters, 7129 facet values, 0 differences; 512 records filtered in about 1 ms on the worktree host (measured, printed by the check) |
| core-configure.log, core-build-release.log, ctest-core-release.log | Qt-free core preset (Release) |
| research-check.log | S860, S861 registered |
| ux-capability-check.log | capability map: 0 orphans, 0 stale, 0 defects |

Implementation notes: the facet lists are rebuilt in place when the choices are unchanged, so toggling a choice with
Space never deletes the item being toggled; object names are literal so the UX inventory extractor sees them.

Not run / not claimed: Debug build, full suites, any provider, any screen-reader session (automation only), human
walkthrough. Configure logs: local user-profile paths replaced by `<user-profile>/`.
