# MG-503 Candidate annotations - evidence (worktree agent, not a gate record)

Spec Kit: specs/503-mg-503-candidate-annotations (specify, clarify, plan, checklist, tasks, analyze, implement,
converge). Converge appended T012 (name the real-file restart test as registered); done here.

| Log | What it shows |
|---|---|
| red-phase-build.log, red-phase.log | build with stub definitions; `core.candidate_annotations`, `test_candidate_annotation_panel` and `test_candidate_feedback_sqlite` FAIL; source revision on the first line of red-phase.log |
| build-release.log | Release build of the feature targets plus candidate store and role context regressions, /W4 /WX clean |
| ctest-release-targeted.log | `core.candidate_annotations`, `test_candidate_feedback_sqlite` (the real SQLite song file restart test, registered under this shared name for MG-503 and MG-504), `test_candidate_annotation_panel`, `core.candidate_store`, `test_role_context`, `core.compare_metrics` (6/6) |
| core-build-release.log, ctest-core-release.log | Qt-free core preset in Release, `core.candidate_annotations` and `core.compare_metrics` |
| research-check.log | S891 registered |
| ux-capability-check.log | capability map: 0 orphans, 0 stale |

During implementation the first run of the core check failed on the privacy check because the word "groove" appears in
the bass role's own context text; the check now looks for distinctive annotation text instead (the implementation did
not change).

What the fixtures are: scripted candidates (mock flag set). Restart is shown by reopening the in-memory workspace and by
closing and reopening a real SQLite song file (also read-only). No provider was contacted.

Not run / not claimed: Debug build (lead gate and CI), full suites, screen-reader session, human walkthrough.
