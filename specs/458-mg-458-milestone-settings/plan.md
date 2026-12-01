# Implementation Plan: MG-458 Milestone settings

**Branch**: `worktree-agent-a7f7444ad5f4fe8bf` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/458-mg-458-milestone-settings/spec.md`

## Summary

Core (`include/midigenesis/orchestration/run_policy.h`, `src/orchestration/run_policy.cpp`, mg_core): a
`RunPolicyService` over the MG-359 session service and the MG-367..369 mode controllers.
`permissionStatements(policy, branch name, branch kind)` produces the explicit sentences (grants and withholdings) for
a policy. `stageMilestones(graph)` suggests the stage split. `preview` returns the statements for a session or refuses
a mode its branch does not allow. `apply` is person-only: it checks everything first (closed session, read-only, branch
kind, limits via `validateLimits`, milestones only in collaborative mode, plan approval and "no task moved" when the
milestones differ from the stored ones). Then it changes the MG-359 mode, defines MG-368 milestones when they changed
(rolling the mode back if that fails), and appends one `run.policy` event (version, mode, milestones, limits, acceptance,
statements, kept tasks with their effective version and transition count). An identical policy stores nothing.
`effectiveFor(task)` returns the version a task works under: the kept version when the latest change kept it and it has
not moved to ready since, else the current one. `stage(session, candidate)` is the policy-aware staging. A task whose
effective policy is guided, or autonomous with hold-all, is held for review (`stageOnDraft` with holdAll). Otherwise the
current mode's own `stage` runs (collaborative or autonomous, which already require the draft and the start record).

GUI (`src/gui/run_policy_panel.{h,cpp}`): `RunPolicyPanel` with three radio buttons (each with a one-line description),
a milestone table (name, plan keys) with "Suggest stage milestones", autonomy limits (requests, minutes, cost in
micro-units) and the acceptance policy, a live statement list ("Allowed: ..." / "Not allowed: ..."), an Apply button, the
current version line, and a status line saying how many tasks the change applies to and which keep their policy.
Read-only and closed sessions disable the controls and give the reason.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel only
**Primary Dependencies**: MG-359 SessionService (setMode), MG-367 GuidedMode/planDigest, MG-368 CollaborativeMode
(defineMilestones, status, stage, stageOnDraft), MG-369 AutonomousMode (validateLimits, stage), MG-358 TaskGraph
**Storage**: `run.policy` events on the session subject; no schema change
**Testing**: `core.run_policy` (Qt-free, memory store), `test_run_policy_panel` (offscreen, SQLite reopen)
**Constraints**: no provider request, task move or song version from applying a policy; GUI has no database access

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: service in mg_core |
| IV Locks | Pass: statements state locks; staging still goes through the workspace lock checks |
| V Test-first | Pass: red build recorded |
| VI Honest | Pass: statements derived from the stored policy and the actual branch; no claims about agent quality |
| Studio 2.0 human control | Pass: person-only changes, main protected, future-only application |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/run_policy.h, src/orchestration/run_policy.cpp
src/gui/run_policy_panel.h, src/gui/run_policy_panel.cpp
tests/core_standalone/run_policy_check.cpp (registered in tests/composer_controls.cmake)
tests/gui/test_run_policy_panel.cpp
docs/round3/research/mg-458-milestone-settings.md
```

## Complexity Tracking

No violations. The mode change and the milestone definition are two existing transactions. A milestone failure after a
mode change is compensated by restoring the previous mode, and both changes stay in the session history. Every failure
that can be checked beforehand is checked before the first write.
