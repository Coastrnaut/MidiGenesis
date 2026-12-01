# MG-472 Agent findings view - evidence (worktree agent, not a gate record)

Spec Kit: specs/472-mg-472-agent-findings-view (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
Analyze fixed one high finding (forbidden-word list vs. registry caveats); converge: no remaining work (tasks.md
unchanged by converge).

| Log | What it shows |
|---|---|
| red-phase-build.log, red-phase.log | Release build with stub definitions (MG-472..476 together) exit 0; `core.agent_findings` and `test_agent_findings_panel` FAIL; source revision on the first line of red-phase.log |
| configure.log | `cmake --preset windows-msvc` exit 0 |
| build-release.log | Release build with the implementation, /W4 /WX clean (no warnings, no errors) |
| ctest-release-targeted.log | findings check and panel plus critic, critique loop, proposal detail, candidate store and metric registry regressions (8/8) |
| core-check-output.log | `agent_findings_check` output including the 64-task x 64-finding timing smoke (4096 findings) |
| core-configure.log, core-build-release.log, ctest-core-release.log | Qt-free core preset, Release (owner decision 2026-12-01: no core Debug in worktrees) |
| research-check.log | S850, S851 registered |
| ux-capability-check.log | capability map rows for the five panel names; at this commit the map also reports the not yet committed MG-473..476 panel names, which their own commits map (final state: 0 orphans, see MG-476) |

Fixture note: findings come from scripted records (a hand-built MG-216 critic report, an MG-455 rationale and an MG-374
round record written directly to the store); no critic run on a real model, no provider. The panel test needed one
correction after the first green run: Qt sends a double-click as press + double-click, so the test now clicks first.

Not run / not claimed: Debug build, full suites, any provider, screen-reader session, human walkthrough.
Logs: local user-profile paths replaced by `<user-profile>`.
