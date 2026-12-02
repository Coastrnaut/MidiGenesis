# MG-454 Approval inbox - evidence (worktree agent, not a gate record)

Spec Kit: specs/454-mg-454-approval-inbox (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
Converge appended T011 (collaborative milestone in review, decided through the inbox) and T012 (read-only refusal);
both done.

| Log | What it shows |
|---|---|
| configure.log | `cmake --preset windows-msvc` exit 0 |
| red-phase-build.log, red-phase.log | build with stub definitions; `core.approval_inbox` and `test_approval_inbox_panel` FAIL; source revision on the first line of red-phase.log |
| build-release.log | Release build of the two targets with the implementation, /W4 /WX clean |
| ctest-release-targeted.log | inbox tests plus guided, collaborative, autonomous and candidate store regressions, including the SQLite mode tests (10/10) |
| build-release-converge.log, ctest-release-converge.log | after converge tasks (2/2) |
| core-configure.log, core-build-debug.log, ctest-core-debug.log, core-build-debug-converge.log, ctest-core-debug-converge.log | Qt-free core preset |
| research-check.log | S812 registered |
| ux-capability-check.log | capability map: 0 orphans, 0 stale |

Implementation note: the first panel run showed that button mnemonics (Alt+A) do not fire on the offscreen platform;
the panel now uses explicit panel shortcuts (Alt+A, Alt+R, Alt+C, Alt+U), as the generator browser does, which also
avoid the main menu access keys.

Not run / not claimed: Debug build, full suites, any provider, any screen-reader session (automation only), human
walkthrough. Configure logs: local user-profile paths replaced by `<user-profile>/`.

## Amendment 2026-12-01: a refused decision keeps its reason (follow-up F4 of the MG-555 journey)

The guided journey (finding F4) saw the Approvals tab write "Not done: <reason>" for a refused approval (a candidate
made stale by an earlier approval) and then re-read the list, which replaced the status with the waiting count, so the
reason was never visible. The panel now keeps the reason (`lastRefusal()`) first in the status line across list
refreshes ("Not done: <reason>. 1 item(s) waiting ...") until the person acts: Refresh, another decision, a comparison or
taking a result in. A stored decision also emits `decided(approved)` so the studio can show a new version at once (F6,
MG-465). F5 (one approval makes the other candidates of the same base stale) is unchanged and is the studio's documented
behaviour; with this fix its refusal reason stays readable. Test (written first): `test_approval_inbox_panel`
(refusalReasonStaysUntilThePersonActs). Logs: `followup-journeys-20261201/red-f4-refusal-reason.txt`, green run alongside.
Also recorded in `docs/round3/migration.md`.
