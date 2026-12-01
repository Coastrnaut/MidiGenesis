# MG-456 Inline correction - evidence (worktree agent, not a gate record)

Spec Kit: specs/456-mg-456-inline-correction (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
Converge appended T012 (remove and lengthen native corrections, length cap); done.

| Log | What it shows |
|---|---|
| configure.log | `cmake --preset windows-msvc` exit 0 |
| red-phase-build.log, red-phase.log | build with stub definitions (the first attempt shows a test compile error, comparing scores with `==`, fixed by comparing canonical JSON); `core.inline_correction` and `test_inline_correction_panel` FAIL; source revision on the first line of red-phase.log |
| build-release.log | Release build of the two targets with the implementation, /W4 /WX clean |
| ctest-release-targeted.log | all five composer review features' tests plus candidate store and guided mode regressions (12/12) |
| build-release-converge.log, ctest-release-converge.log | after converge task T012 (2/2) |
| core-configure.log, core-build-release.log, ctest-core-release.log | Qt-free core preset in Release (owner rule 2026-12-01: core Release, not core Debug), all five composer review core checks |
| research-check.log | S814 registered |
| ux-capability-check.log | capability map: 0 orphans, 0 stale |
| ctest-governance-docs.log | `ctest -R "^(governance|docs)\."` on the final branch state |

What the fixtures are: scripted parent candidates (mock flag set) and native offline corrections. No provider was
contacted and no real model correction was produced.

Known limitation (documented in plan.md): a crash between storing the child and its lineage link leaves a valid child
without the link; a repeat is then refused as equal to an existing candidate.

Not run / not claimed: Debug build, full suites, any provider, screen-reader session, human walkthrough.
Configure logs: local user-profile paths replaced by `<user-profile>/`.
