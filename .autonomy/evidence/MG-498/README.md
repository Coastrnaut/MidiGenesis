# MG-498 Before/after note diff - evidence (worktree agent, not a gate record)

Spec Kit: specs/498-mg-498-before-after-note-diff (specify, clarify, plan, checklist, tasks, analyze, implement,
converge). Converge found no remaining work.

| Log | What it shows |
|---|---|
| configure.log | `cmake --preset windows-msvc` exit 0 |
| red-phase-build.log, red-phase.log | build with stub definitions (earlier attempts in the same file history: an ambiguous `ChangeKind` name in the test and a shadowed local, both fixed in the test; then a stale AUTOMOC timestamp regenerated); `core.note_diff` and `test_candidate_diff_panel` FAIL; source revision on the first line of red-phase.log |
| build-release.log | Release build with the implementation (and the panel's selection scope fix), /W4 /WX clean |
| ctest-release-targeted.log | MG-498 tests plus MG-427 overlay (core and widget), MG-455 proposal detail and MG-497 browser regressions (6/6) |
| core-configure.log, core-build-release.log, ctest-core-release.log | Qt-free core preset in Release, `core.note_diff` and `core.candidate_browser` |
| research-check.log | S881 registered |
| ux-capability-check.log | capability map: 0 orphans, 0 stale |
| ctest-governance-docs.log | `ctest -R "^(governance|docs)\."` on the final branch state |

Independent fixture: the expected change list (kind, note ID, changed fields, bar and beat across a 4/4 -> 3/4 meter
change, cue and label) is written literally in tests/core_standalone/note_diff_check.cpp; candidate pairs are checked
against an ID-keyed comparison written in the test. Stored candidates are scripted fixtures (mock flag set). No provider
was contacted.

Not run / not claimed: Debug build, full suites, any provider, screen-reader session, human walkthrough.
Configure logs: local user-profile paths replaced by `<user-profile>/`.
