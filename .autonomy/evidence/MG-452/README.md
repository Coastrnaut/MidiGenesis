# MG-452 Plan editing - evidence (worktree agent, not a gate record)

Spec Kit: specs/452-mg-452-plan-editing (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
Converge appended one LOW task (T017, FR-006 reject -> new revision -> start); implemented and re-run.

| Log | What it shows |
|---|---|
| configure.log | `cmake --preset windows-msvc` exit 0 |
| red-phase-build.log, red-phase.log | Release build with stub definitions; `core.plan_editing` and `test_plan_editor_panel` FAIL (source revision on the first line of red-phase.log, before the feature commit) |
| build-release.log | Release build of the two targets with the implementation, /W4 /WX clean |
| ctest-release-targeted.log | plan editing tests plus task DAG, session, guided and collaborative regressions (10/10) |
| build-release-converge.log, ctest-release-converge.log | after converge task T017 (2/2) |
| core-configure.log, core-build-debug.log, ctest-core-debug.log | Qt-free core preset: build and `core.plan_editing` |
| research-check.log | `python -I scripts/research_check.py` OK (S810 registered) |
| ux-capability-check.log | capability map: 0 orphans, 0 stale |
| ctest-governance-docs.log | `ctest -R "^(governance|docs)\."` |

Measured: preview of a 64-section plan 1.07 ms on this host (plan_editing_check prints it; bound 50 ms).

Not run / not claimed: Debug build (owner speed rule; the lead gate compiles Debug), full suites, any real provider,
any human walkthrough. The panel is undocked (Studio 2.0 shell hosts it later).

The configure logs had the local Python install path replaced by `<user-profile>/` (repository hygiene); nothing else was edited.
