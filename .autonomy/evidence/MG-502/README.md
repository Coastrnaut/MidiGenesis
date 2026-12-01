# MG-502 Compare metrics - evidence (worktree agent, not a gate record)

Spec Kit: specs/502-mg-502-compare-metrics (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
Converge appended T014 (a style choice in the panel, so the person can choose the style for target ranges); done.

| Log | What it shows |
|---|---|
| configure.log | `cmake --preset windows-msvc` exit 0 (fresh worktree build directory) |
| red-phase-build.log, red-phase.log | build with stub definitions; `core.compare_metrics` and `test_compare_metrics_panel` FAIL; source revision on the first line of red-phase.log |
| build-release.log | Release build of the two targets with the implementation, /W4 /WX clean |
| ctest-release-targeted.log | compare metrics, panel, candidate store, proposal detail, inline correction, metric baseline and catalog target (9/9) |
| build-release-converge.log, ctest-release-converge.log | after converge task T014 (2/2) |
| core-configure.log, core-build-release.log, ctest-core-release.log | Qt-free core preset in Release (owner rule 2026-12-01), `core.compare_metrics` (1/1). The core build also compiled the next feature's stub files present in the worktree at that time. |
| research-check.log | S890 registered |
| ux-capability-check.log | capability map: 0 orphans, 0 stale (before T014's one added row; re-run in later features) |
| ctest-governance-docs.log | `ctest -R "^(governance|docs)\."` 52/52 |

Measured in the core check on this host: 8 candidates plus base over 103 symbolic metrics in 18 ms (one run; not a
performance claim beyond this fixture).

What the fixtures are: scripted candidates (mock flag set) of the shared session fixture. No provider was contacted, no
listening judgement was made, and no value is presented as musical quality.

Not run / not claimed: Debug build (lead gate and CI), full suites, screen-reader session, human walkthrough.
Configure logs: local user-profile paths replaced by `<user-profile>/`.
