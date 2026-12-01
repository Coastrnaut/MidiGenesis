# MG-504 Preference feedback - evidence (worktree agent, not a gate record)

Spec Kit: specs/504-mg-504-preference-feedback (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
Converge appended T012 (a damaged stored choice is reported); done.

| Log | What it shows |
|---|---|
| red-phase-build.log, red-phase.log | build with stub definitions; `core.preference_feedback` and `test_candidate_feedback_sqlite` FAIL and the panel test does not link (stub, stale moc list); source revision on the first line of red-phase.log |
| configure.log | re-run of `cmake --preset windows-msvc` (the new panel header was missing from the generated moc list; a stale autogen timestamp was then removed so moc ran for it) |
| build-release.log, build-release-panel.log | Release build of the feature targets and the panel test, /W4 /WX clean |
| ctest-release-targeted.log | `core.preference_feedback`, `test_candidate_feedback_sqlite` (real SQLite file: choices, reset and reopen read-only), `test_preference_feedback_panel`, `test_preference_model` (MG-283 regression), `core.candidate_annotations`, `core.compare_metrics`, `core.candidate_store` (7/7) |
| build-release-converge.log, ctest-release-converge.log | after converge task T012 (1/1) |
| core-build-release.log, ctest-core-release.log | Qt-free core preset in Release, three candidate comparison core checks (3/3) |
| research-check.log | S892 registered |
| ux-capability-check.log | capability map: 0 orphans, 0 stale |

What the fixtures are: scripted candidates (mock flag set); choices are entered by the test as the person. "No
external transfer" is shown by zero provider attempt rows and no reason text in the task's role context; the module has
no network path. No model is trained.

Not run / not claimed: Debug build (lead gate and CI), full suites, screen-reader session, human walkthrough.
Configure logs: local user-profile paths replaced by `<user-profile>/`.
