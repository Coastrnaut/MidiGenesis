# MG-453 Region instructions - evidence (worktree agent, not a gate record)

Spec Kit: specs/453-mg-453-region-instructions (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
Converge appended one MEDIUM task (T015: saved instructions written for an older song version are marked); done.

| Log | What it shows |
|---|---|
| configure.log | `cmake --preset windows-msvc` exit 0 |
| red-phase-build.log, red-phase.log | build with stub definitions (the first attempt shows a stale Qt AUTOMOC step for the new panel header; running the target's autogen step fixed it); `core.region_instructions` and `test_region_instruction_panel` FAIL; source revision on the first line of red-phase.log |
| build-release.log | Release build of the two targets with the implementation, /W4 /WX clean |
| ctest-release-targeted.log | region instruction tests plus MG-362 result ingestion and MG-443 region lock regressions (5/5) |
| build-release-converge.log, ctest-release-converge.log | after converge task T015 (2/2) |
| core-configure.log, core-build-debug.log, ctest-core-debug.log | Qt-free core preset (3/3) |
| research-check.log | S811 registered |
| ux-capability-check.log | capability map: 0 orphans, 0 stale |

One test case was corrected during implementation: the region-lock patch set a note to the pitch it already had (no
change, so correctly no lock violation); the case now changes the pitch and is refused.

Measured: resolve + payload for a 100,000-note song 1.6 ms on this host (bound 200 ms).

Not run / not claimed: Debug build, full suites, any provider (nothing is sent by this feature), human walkthrough.
Configure logs: local user-profile paths replaced by `<user-profile>/`.
