# MG-328 evidence

Logs of the MGL bridge feature (configure, builds, targeted and core tests, red phase) are alongside.

## Amendment 2026-12-01: a plan that declares LOCK compiles into a song workspace (follow-up F2 of the MG-552..557 journeys)

The task success harness (docs/round3/evaluation/task-success.md, finding F2) found that the composer workbench could
not load its own fixture plan (`HARMONY { ...; LOCK BAR 2 }`) into a song workspace: `compilePlan` committed the whole
compile as one `mgl_compile` version, and the workspace service refuses any lock change that is not the person's
`lock_change` (`ws.service.locked`, "lock changes need kind lock_change"). The journeys removed the lock first.

Fix (`src/workspace/plan_bridge.cpp`, used by `StudioDocument::commitPlan`, so the composer workbench and the MGL editor
share it): when the compiled song's locks differ from the current song's, the compile is stored on the one commit path as
two versions by the person: first the compiled music with the locks the song already had (`mgl_compile`, plan attached,
mirror set), then the plan's locks on that music (`lock_change`, a lock-only change, so the plan stays attached per
FR-004). A plan without lock changes stays one version. The service's lock rules are unchanged (only the person's lock
change may change locks; locked material stays unchanged). If the second step were refused, the first version (a
complete attached compile) stays and the error says that the plan's locks were not stored. Undo removes the locks first,
then the compile.

Test (written first): `core.workspace_plan_bridge_standalone` group `checkCompileWithPlanLock` (two versions in order,
plan attached, chord lock stored, recompiling the same plan needs no second lock version, a stale compile writes
nothing). Logs: `followup-journeys-20261201/red-f2-plan-lock.log` (refused with `ws.service.locked`),
`followup-journeys-20261201/green-core-release.log`. The GUI check `test_journey_followups`
(workbenchPlanWithLockAndDetachedReason) loads the plan through the workbench in a studio window. The harness journeys no
longer strip the lock. Also recorded in `docs/round3/migration.md`.
