# MG-474 Task conflict view - evidence (worktree agent, not a gate record)

Spec Kit: specs/474-mg-474-task-conflict-view (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
Analyze: no high findings; converge: no remaining work (tasks.md unchanged by converge).

| Log | What it shows |
|---|---|
| red-phase-build.log, red-phase.log | Release build with stub definitions (MG-472..476 together) exit 0; `core.task_conflicts` and `test_task_conflict_panel` FAIL; source revision on the first line of red-phase.log |
| configure.log | `cmake --preset windows-msvc` exit 0 |
| build-release.log | Release build with the implementation, /W4 /WX clean |
| ctest-release-targeted.log | conflict check and panel plus conflict resolution, approval inbox, guided mode and candidate store regressions (10/10) |
| core-check-output.log | `task_conflicts_check` output including the 64-task / 64-candidate timing smoke |
| core-configure.log, core-build-release.log, ctest-core-release.log | Qt-free core preset, Release |
| research-check.log | S853 registered |
| ux-capability-check.log | rows for the eleven conflict panel names; remaining orphans are the not yet committed MG-475/476 panels |

Fixture note: guided session with scripted candidates (mock flag set) that add Bass notes; manual edits through the
person's document bridge; rebase and reject run through the existing MG-365 and mode-decision code. Change after the
first build: the UX capability extractor requires literal object names, so the panel's table and button helpers no
longer take names; each name is set with a literal `setObjectName` at the call site.

Not run / not claimed: Debug build, full suites, any provider, screen-reader session, human walkthrough.
Logs: local user-profile paths replaced by `<user-profile>`.
