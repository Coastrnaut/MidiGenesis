# MG-478 Task queue controls - evidence (worktree agent, not a gate record)

Spec Kit: specs/478-mg-478-task-queue-controls (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
Converge appended T013 (damaged session refused, nothing stored) and T014 (over-long skip reason refused); both done.
The skip reason is now validated before the dependency check (found by T014).

| Log | What it shows |
|---|---|
| configure.log | `cmake --preset windows-msvc` exit 0 |
| red-phase-build.log, red-phase.log | build with stub definitions; `core.queue_controls` and `test_queue_controls_panel` FAIL; source revision on the first line of red-phase.log |
| build-release.log, ctest-release-targeted.log | implementation, /W4 /WX clean; 2/2 |
| build-release-regression.log, ctest-release-regression.log | 7/7: MG-478 and MG-477 tests, session service, task assignment, approval inbox |
| build-release-converge.log, ctest-release-converge.log | after converge (2/2): skip oracle 16 tasks 0 differences; move oracle 40 accepted, 24 refused, 0 differences; 512-task queue view about 30 ms on the worktree host (measured, printed) |
| core-build-release.log, ctest-core-release.log | Qt-free core preset (Release), after converge |
| research-check.log | S862, S863 registered; S791 reused |
| ux-capability-check.log | capability map: 0 orphans, 0 stale, 0 defects |

Divergence note: MG-459 session controls and MG-460 task next action were merged on main while this feature was in
progress; MG-478 uses only the MG-357..359 lifecycle, DAG and session services and does not depend on them.

Not run / not claimed: Debug build, full suites, any provider, any screen-reader session (automation only), human
walkthrough. Logs: local user-profile paths replaced by `<user-profile>/`.
