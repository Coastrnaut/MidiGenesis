# MG-481 Visualization integration - evidence (worktree agent, not a gate record)

Spec Kit: specs/481-mg-481-visualization-integration (specify, clarify, plan, checklist, tasks, analyze, implement,
converge).

Part 1 (integration checks). A seeded scenario (tests/core_standalone/visualization_fixture.h; scripted and mock
results only, nothing sent): four roles with stored candidates, a conflict recorded by the MG-365 rebase check, a
failed harmony task retried by the person, a queue move, a skipped review, a rhythm role configuration applied through
the MG-461 handoff, two tasks running at close (one with a dispatch intent).

| Log | What it shows |
|---|---|
| configure.log | `cmake --preset windows-msvc` exit 0 (after merging main with MG-472..476) |
| red-phase.log, red-phase-build.log, red-phase-build-2.log | the scenario seed stubbed to fail: both checks FAIL (the first GUI run was "Not Run" because the merged mg_gui moc output was stale in this build folder; regenerated, second run FAILS as expected); source revision on the first line |
| build-release.log | checks with the real scenario, /W4 /WX clean |
| build-release-regression.log, ctest-release-regression.log | 23/23: every MG-477..481 and MG-472..476 check and panel test, approval inbox, provider handoff |
| build-release-relabel.log, ctest-release-relabel.log | 4/4 after the role-facing labels lost the word "agent" (ux.glossary) |
| core-configure.log, core-build-release.log, ctest-core-release.log | Qt-free core preset: views before and after reopening 0 differences; history 50 records before, 53 after (2 restart transitions + the session status record) |
| research-check.log, ux-glossary-check.log, ux-capability-check.log | S867 registered; glossary 0 defects; capability map 0 orphans, 0 stale |

Part 2 (Roles dock, at the lead's request). dockRoles in the Studio 2.0 shell with View > Roles; keyboard.md and
capability rows; queue moves moved to Ctrl+Up / Ctrl+Down because Alt+E is the Edit menu key.

| Log | What it shows |
|---|---|
| build-release-dock.log, build-release-shell.log | host, shell, tests built, /W4 /WX clean |
| ctest-release-shell.log | 36/36: shell core checks, Roles dock test, shell parity, keyboard action map, focus traversal, accessibility gate and review, accessible naming, professional mode, responsive layout, dock consolidation, notifications, context inspector, undocked windows, session view restore, shortcut help, first-run accessibility, queue and role settings panels, visualization integration |
| core-build-release-shell.log, ctest-core-release-shell.log | 4/4 core shell layout, consolidation, responsive and visualization checks |

Divergence: MG-467..471 (role catalog, task cards, progress map, timeline task events, provenance badges) were not
merged on main when parts 1 and 2 were built; see the part 3 section below for what was integrated after the lead's
merge.

Part 3 (after merging main, which brought in MG-467..471, merge d9d15feb). The Roles dock also hosts the role catalog,
role task cards and progress map (View > Roles > Catalog / Task cards / Progress map, Alt+V, R, A / D / P); with no
durable sessions the dock shows the catalog, task cards, progress map and the song-wide views. The MG-470 task event
strip sits directly under the arrangement timeline on the Arrange page (over the shared selection, refreshed when
another song is opened). keyboard.md and the capability map list the three new actions and mark the hosted MG-467..470
and MG-472..480 panel rows as placed (no "not docked yet"). Access-key fix in the MG-474 conflict panel: "Rej&ect B"
clashed with the Edit menu key and is now "Reject B (&X)".

| Log | What it shows |
|---|---|
| build-release-studio.log, ctest-release-studio.log | 12/12 studio suites (part 2, before the merge) |
| configure-part3.log, build-release-part3.log | configure and Release build of the shell, dock test and the MG-467..471 panel tests, /W4 /WX clean |
| build-release-part3-suite.log, ctest-release-part3.log | 36/37: dock, conflict panel, MG-467..471 panel tests, visualization integration, shell and accessibility suite, studio suites |
| ctest-release-part3-studio-rerun.log, test-studio-direct-runs.log | the one failure is `test_studio::jobsResponsiveCancelTimeoutRetry` (`ticks > 5`, a 10 ms heartbeat during a 150 ms wait), a timing check already noted as load-dependent in the MG-526 evidence; it runs in the classic shell, which these changes do not touch; direct runs passed 2 of 3 with the machine at 95% CPU from other builds |
| ux-capability-check-part3.log, ux-glossary-check-part3.log, research-check-part3.log | capability map 0 orphans, 0 stale, 0 defects; glossary 0 defects; sources valid |

Convergence (speckit-converge appended T010, T011). The seeded restart scenario now also maps the merged MG-468 task
cards (each task once, state and provider equal, results exactly the stored candidates), the MG-469 progress map (task
and cancelled counts equal, cells name only durable live tasks, all 15 live tasks placed) and the MG-470 timeline
events (one task event per task with its state, proposal markers exactly the stored candidates), before and after
reopening. A mutation run (markers required empty, cancelled required 0) failed with 2 differences, so the new checks
are live; the real check passes.

| Log | What it shows |
|---|---|
| build-release-converge.log, ctest-release-converge.log | 9/9: both integration checks plus the MG-477..480 checks and panel tests |
| core-build-release-converge.log, ctest-core-release-converge.log | Qt-free core preset: integration, shell layout, MG-477..480 and MG-467..470 core checks |

Divergences left: the MG-467 role catalog lists roles, not tasks, so it is outside the task mapping (covered by its own
tests and the dock test); the MG-471 provenance badge is shown inside the task cards and other panels, not as a
separate view.

Not run / not claimed: Debug build, full suites, any provider, any screen-reader session (automation only), human
walkthrough. Logs: local user-profile paths replaced by `<user-profile>/`.
