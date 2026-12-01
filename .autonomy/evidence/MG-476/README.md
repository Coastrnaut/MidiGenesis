# MG-476 Stage history - evidence (worktree agent, not a gate record)

Spec Kit: specs/476-mg-476-stage-history (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
Analyze fixed one high finding (a note when the bounded checkpoint scan reaches its limit, never a silent omission);
converge: no remaining work (tasks.md unchanged by converge).

| Log | What it shows |
|---|---|
| red-phase-build.log, red-phase.log | Release build with stub definitions (MG-472..476 together) exit 0; `core.stage_history` and `test_stage_history_panel` FAIL; source revision on the first line of red-phase.log |
| configure.log | `cmake --preset windows-msvc` exit 0 |
| build-release.log | Release build with the implementation, /W4 /WX clean |
| ctest-release-targeted.log | stage history check and panel plus session service, guided mode, pause/resume and checkpoint regressions (9/9) |
| core-check-output.log | `stage_history_check` output including the 1000-entry timing smoke |
| core-configure.log, core-build-release.log, ctest-core-release.log | Qt-free core preset, Release |
| research-check.log | S855 registered (502 sources, all features covered) |
| ux-capability-check.log | final state of the branch: 0 orphans, 0 stale, 0 defects (all MG-472..476 panels mapped) |
| ctest-governance-docs.log | `ctest --preset windows-msvc-release -R "^(governance|docs|ux)\."` on the final branch state |

Fixture note: one deterministic clock for the song, sessions and decisions; stage changes, pause/resume, decisions and
checkpoints are made through the existing services; the reopen is a new workspace service on the same in-memory
store (the SQLite store is exercised by the existing sqlite suites, not by this check). No owner walkthrough of a
days-later reopen was performed.

Cross-feature wording fix in this commit: the final `ux.glossary` run flagged the avoided word "agent" in the
capability-map navigation labels of MG-472..475 ("Compose workspace > Agents > ...") and in three panel accessible
names; they now say "Roles" / "Role findings" / "Role hand-offs" / "Role result summaries" (glossary term). Panel
tests and the ux checks were rerun after the change (25/25 with the ux suite; build-release.log is that build).

Not run / not claimed: Debug build, full suites, any provider, screen-reader session, human walkthrough.
Logs: local user-profile paths replaced by `<user-profile>`.
