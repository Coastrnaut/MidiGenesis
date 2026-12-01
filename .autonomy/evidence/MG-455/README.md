# MG-455 Proposal detail - evidence (worktree agent, not a gate record)

Spec Kit: specs/455-mg-455-proposal-detail (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
Converge: no remaining work (tasks.md unchanged by converge).

| Log | What it shows |
|---|---|
| configure.log | `cmake --preset windows-msvc` exit 0 |
| red-phase-build.log, red-phase.log | build with stub definitions; `core.proposal_detail` and `test_proposal_detail_panel` FAIL; source revision on the first line of red-phase.log |
| build-release.log | Release build of the two targets with the implementation, /W4 /WX clean |
| ctest-release-targeted.log | detail tests plus candidate store, provider audit and result ingestion regressions (5/5) |
| core-configure.log, core-build-debug.log, ctest-core-debug.log | Qt-free core preset (2/2) |
| research-check.log | S813 registered (category corrected to an allowed value before the passing run) |
| ux-capability-check.log | capability map: 0 orphans, 0 stale |

What the fixtures are: scripted candidates (mock flag set, labelled "scripted test result (mock), not a real model"),
a native candidate (offline profile) and one scripted mock audit row. No real provider result was produced or inspected.

Not run / not claimed: Debug build, full suites, any provider, screen-reader session, human walkthrough.
Configure logs: local user-profile paths replaced by `<user-profile>/`.
