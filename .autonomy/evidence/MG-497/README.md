# MG-497 Candidate browser - evidence (worktree agent, not a gate record)

Spec Kit: specs/497-mg-497-candidate-browser (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
Converge appended T015 (creation time in the row text and panel, FR-002); done.

| Log | What it shows |
|---|---|
| configure.log | `cmake --preset windows-msvc` exit 0 |
| red-phase-build.log, red-phase.log | full Release build with stub definitions of the read model; `core.candidate_browser` and `test_candidate_browser_panel` FAIL (source revision on the first line of red-phase.log) |
| build-release.log | Release build of the two targets with the implementation, /W4 /WX clean |
| ctest-release-targeted.log | MG-497 tests plus MG-454 approval inbox and MG-455 proposal detail regressions (5/5) |
| build-release-converge.log, ctest-release-converge.log | after converge task T015 (2/2) |
| core-configure.log, core-build-release.log, ctest-core-release.log | Qt-free core preset in Release (owner rule 2026-12-01), `core.candidate_browser` |
| research-check.log | S880 registered |
| ux-capability-check.log | capability map: 0 orphans, 0 stale |
| ctest-governance-docs.log | `ctest -R "^(governance|docs)\."` 52/52 |

What the fixtures are: scripted candidates (mock flag set, "scripted-fixture" model label) stored through the real
MG-363 candidate store, and real durable mode decisions made by the test as the person. No provider was contacted.

Measured on this host (Release): 500 stored candidates listed in about 0.2 s (bound 2 s; printed by the check).

Not run / not claimed: Debug build, full suites, any provider, screen-reader session, human walkthrough.
Configure logs: local user-profile paths replaced by `<user-profile>/`.
