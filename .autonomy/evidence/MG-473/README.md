# MG-473 Agent handoff view - evidence (worktree agent, not a gate record)

Spec Kit: specs/473-mg-473-agent-handoff-view (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
Analyze: no high findings; converge: no remaining work (tasks.md unchanged by converge).

| Log | What it shows |
|---|---|
| red-phase-build.log, red-phase.log | Release build with stub definitions (MG-472..476 together) exit 0; `core.agent_handoff` and `test_agent_handoff_panel` FAIL; source revision on the first line of red-phase.log |
| configure.log | `cmake --preset windows-msvc` exit 0 |
| build-release.log | Release build with the implementation, /W4 /WX clean |
| ctest-release-targeted.log | handoff check and panel plus session service, task assignment, task DAG, candidate store, dependency invalidation, guided mode and approval inbox regressions (10/10) |
| core-check-output.log | `agent_handoff_check` output including the 64-task timing smoke |
| core-configure.log, core-build-release.log, ctest-core-release.log | Qt-free core preset, Release |
| research-check.log | S852 registered |
| ux-capability-check.log | rows for the five handoff panel names; the remaining orphans are the not yet committed MG-474..476 panels (final state: see MG-476) |

Fixture note: guided session with scripted candidates (mock flag set), a scripted summarized and quarantined
task.result, a stale label written through MG-364 `recordStaleLabels`, and a person's reassignment to a pp_ profile
id that names no real provider. Test correction after the first green build: the damaged-record case first wrote a
non-JSON task.result payload, which MG-359 session loading itself refuses (orch.session.corrupt); the fixture now
writes well-formed JSON with a malformed outcome, which this view reports as a note.

Not run / not claimed: Debug build, full suites, any provider, screen-reader session, human walkthrough.
Logs: local user-profile paths replaced by `<user-profile>`.
