# MG-499 Side-by-side roll - evidence (worktree agent, not a gate record)

Spec Kit: specs/499-mg-499-side-by-side-roll (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
Converge appended T014 (missing-candidate and no-promotion-for-direct-songs checks); done.

| Log | What it shows |
|---|---|
| configure.log | `cmake --preset windows-msvc` exit 0 |
| red-phase-build.log, red-phase.log | build with stub synchronization, mapping and a sink that accepts edits; `core.compare_sync` and `test_side_by_side_panel` FAIL; source revision on the first line of red-phase.log |
| build-release.log | Release build with the implementation, /W4 /WX clean |
| ctest-release-targeted.log | MG-499 tests plus layered roll regressions (proposal widget, gate, core proposal) and MG-498 (7/7) |
| build-release-converge.log, ctest-release-converge.log | after converge task T014 (2/2) |
| core-configure.log, core-build-release.log, ctest-core-release.log | Qt-free core preset in Release, `core.compare_sync` and `core.note_diff` |
| research-check.log | S882 registered |
| ux-capability-check.log | capability map: 0 orphans, 0 stale |
| ctest-governance-docs.log | `ctest -R "^(governance|docs)\."` |

Immutability evidence (test_side_by_side_panel): delete, Alt+Up move and draw (B, Ctrl+Enter) on both rolls are refused
through the read-only sink (refusals counted); the base and candidate song bytes, the stored candidate's version bytes,
the workspace event count and the main head are unchanged; promotion emits nothing when declined, one request when
confirmed, and the song changes only through the person's existing approval call. Stored candidates are scripted
fixtures (mock flag set); no provider was contacted.

Not run / not claimed: Debug build, full suites, screen-reader session, human walkthrough.
Configure logs: local user-profile paths replaced by `<user-profile>/`.
