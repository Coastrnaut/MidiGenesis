# MG-475 Agent result summaries - evidence (worktree agent, not a gate record)

Spec Kit: specs/475-mg-475-agent-result-summaries (specify, clarify, plan, checklist, tasks, analyze, implement,
converge). Analyze fixed one high finding (the cancelled-task case uses the MG-357 single-task cancel, not a second
session); converge: no remaining work (tasks.md unchanged by converge).

| Log | What it shows |
|---|---|
| red-phase-build.log, red-phase.log | Release build with stub definitions (MG-472..476 together) exit 0; `core.result_summaries` and `test_result_summary_panel` FAIL; source revision on the first line of red-phase.log |
| configure.log | `cmake --preset windows-msvc` exit 0 |
| build-release.log | Release build with the implementation, /W4 /WX clean |
| ctest-release-targeted.log | summaries check and panel plus candidate store, guided mode, conflict resolution, dependency invalidation and proposal detail regressions (11/11) |
| core-check-output.log | `result_summaries_check` output including the 64-candidate timing smoke |
| core-configure.log, core-build-release.log, ctest-core-release.log | Qt-free core preset, Release |
| research-check.log | S854 registered |
| ux-capability-check.log | rows for the five summary panel names; the remaining orphans are the not yet committed MG-476 panel |

Fixture note: guided session with scripted candidates (mock flag set); approvals, rejections, a single-task cancel,
a stale label (MG-364), a recorded conflict and a rebase (MG-365) all through existing code. Test corrections after
the first green build (all in the fixture, none in the feature code): (1) the person's document bridge is re-attached
after an approval moved main; (2) manual edits pick the note by its bar instead of its index (an approved candidate
had inserted a note); (3) a task pointer into a temporary session view was kept past the statement and made the
cancel step flaky - the view is now named; (4) the damaged task.result fixture is well-formed JSON with a malformed
outcome (non-JSON task events are refused by MG-359 session loading itself). Five consecutive parallel runs passed
after the fixes.

Not run / not claimed: Debug build, full suites, any provider, screen-reader session, human walkthrough.
Logs: local user-profile paths replaced by `<user-profile>`.
