# Specification analysis: MG-3629 (backfill, 2026-12-18)

`/speckit-analyze`, read-only, over spec.md, plan.md, tasks.md, amendments 001-003 and the backfilled research.md,
data-model.md, contracts/lifecycle.md and quickstart.md, checked against the code on origin/proto/1217 08098016e
(include/midigenesis/workspace/experiment_controller.h, src/workspace/experiment_controller.cpp,
src/cli/lifecycle_cli.cpp, tests/workspace/experiment/experiment_controller_check.cpp, tests/cli/lifecycle_cli.cmake).
spec.md, plan.md and tasks.md were part of batch gate 20261217T051341Z and are not edited.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | spec.md FR-8, SC-4, Definitions ("last good pointer") | The code keeps no separate "last good pointer" field. The run record (run.json, rewritten atomically at each step boundary) and the immutable receipts play that role: after a crash or an interruption, resume reuses the verified receipts. Overload is handled by admission: QUIET or disk pressure pauses dispatch, running steps finish and are recorded, and pending steps stay pending. The controller never moves a selection pointer (`pointer_changed` is false). No test is named "forced overload restores the last good pointer". | Lead's call: accept the run record as the last good pointer (the Definitions sentence fits it), or add an amendment that names it and a drill. Reported, not appended (tasks.md is gated). |
| I1 | Inconsistency | LOW | spec.md SC-1; tasks.md notes; include/midigenesis/workspace/experiment_schedule.h Limits | SC-1 names 4 workers; the cap is 2 (MG-3630 admission). Recorded in the tasks.md notes and research.md R5. | None. |
| I2 | Inconsistency | LOW | plan.md Tests; amendments 002, 003 | The plan names `mcp.chart_experiment_lifecycle` and scripts/experiment.py; the stdio route is tested by `mcp.chart_cli_parity` and the scripts moved to scripts/experiments/review (T007 moved to MG-3696). | None; the amendments record it. |
| I3 | Inconsistency | LOW | spec.md FR-10; src/workspace/experiment_controller.cpp:607-609 | FR-10 says a step over its wall-clock limit is "recorded failed with cause `limit.wall_seconds`". The code records state `timeout` with that cause. A timeout is a non-completed state like failed, and FR-14 treats both as unknown for predicates, so nothing downstream differs. | None for behaviour; the contract states the actual state. |
| C1 | Coverage | LOW | SC-4; src/workspace/experiment_controller.cpp:610-612 | The per-step memory limit is enforced (`limit.memory`, state failed); research and the contract name it now. | None. |

## Coverage

| Requirement | Task(s) | Test |
|---|---|---|
| FR-1 | T002 (amendment 001 T009) | cli.experiment_lifecycle, mcp.chart_cli_parity, core.experiment_contract |
| FR-2 | T001 | core.experiment_controller |
| FR-3 | T003 (amendment 001 A1) | core.experiment_controller, core.experiment_audibility_guard |
| FR-4, FR-16 | T005 | core.experiment_rotation_9a |
| FR-5 | T006 | core.experiment_controller (124 drill, serial = parallel) |
| FR-6, FR-11 | T004 | core.experiment_controller, cli.experiment_lifecycle |
| FR-7, FR-17 | T003 | core.experiment_controller, cli.experiment_lifecycle |
| FR-8 | T006 | core.experiment_limits (see U1) |
| FR-9 | all | governance.qt_free_core; offline fixtures |
| FR-10, FR-12 | T002, T004 | cli.experiment_lifecycle, core.experiment_controller |
| FR-13 | T004 (amendment 001 A2 for credit) | core.experiment_controller |
| FR-14, FR-15 | T002 | core.experiment_controller |
| SC-1..SC-8 | T003..T006 | see quickstart.md |

Constitution: no conflict. The controller is in mg_core (Qt-free), offline, with no provider, DAW start or resend;
records are deterministic. The backfilled artifacts describe the built code and add no requirement.

Metrics: 17 functional requirements, 8 success criteria, 8 tasks (T007 moved to MG-3696) plus amendment tasks; coverage
100% by task; ambiguities 1 (U1); duplications 0; critical 0.

Next actions: U1 is the lead's decision; nothing else blocks recording.

## Convergence (2026-12-18)

`/speckit-converge` checked FR-1..FR-17, SC-1..SC-8, plan decisions, amendments 001-003 and the Qt-free and offline
rules against 08098016e. Result: one real gap, reported here and not appended, because tasks.md is gated.

| ID | Gap | Severity | Source | Evidence | Remaining work |
|----|-----|----------|--------|----------|----------------|
| F1 | partial | MEDIUM | FR-8, SC-4, Definitions "Last good pointer", T006 (ticked) | The spec defines the last good pointer as "the run record's reference to the newest step whose receipt is complete and verified". run.json carries no such reference: its fields are cancel_seen, catalogue_root, decision, lease_generation, memory, memory_as, memory_root, nodes, route, route_closed, run_id, state and stop. Recovery works through per-step states and verified receipts (interrupted and resumed with 1 and 2 workers in core.experiment_controller; QUIET and disk pressure pause dispatch in core.experiment_limits). No drill is named "a forced overload restores the last good pointer". | Lead's call: (a) an amendment saying the per-step states plus verified receipts are the last good pointer, naming the existing drills; or (b) a new MG id that writes a `last_good` step id to run.json and adds a forced-overload drill. Neither moves a number Music's lane uses. |

Everything else is met. tasks.md is unchanged.

## Follow-up (2026-12-18, lead ruling on F1)

MG-3629 has not passed, so cycle-time rule 8 does not apply. F1 is built inside MG-3629: converge appended T014 and T015
to tasks.md.
- run.json now carries `last_good`, which moves only after the receipt reads back and verifies, and `restored_from` on
  a resume.
- The named drill is `core.experiment_overload`.
- result.json and proposal.json are unchanged, so nothing Music's lane reads moves.

The four LOW notes are reconciled in the backfilled docs. spec.md and plan.md stay gated.

| Note | Where it is reconciled |
|---|---|
| I1 SC-1 "4 workers" against the cap of 2 | research.md R5; quickstart (SC-1 with the two-worker cap) |
| I2 plan's `mcp.chart_experiment_lifecycle` and scripts | research.md dependencies; quickstart row for `mcp.chart_cli_parity`; T007 moved to MG-3696 |
| I3 wall limit recorded `timeout`, FR-10 says failed | research.md R5b; contract code table |
| C1 `limit.memory` | research.md R5b; contract code table; quickstart row for core.experiment_limits |
