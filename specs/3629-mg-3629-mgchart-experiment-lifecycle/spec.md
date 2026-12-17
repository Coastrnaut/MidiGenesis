# MG-3629 · MGChart experiment controller (F20 lifecycle, F21 scheduling)

Programme rows F20 (this id) and F21 (MG-3630) share one controller. Owner decision 115, 2026-12-16.

## Scenarios

1. (P1) A reviewer declares an experiment for one title with its target card (MG-3626). The controller plans it, runs it, reports status and either retains the reference or proposes a candidate. Credit waits for independent acceptance (MG-3628).
2. (P1) A run is interrupted (crash, cancel, power loss). Resume finishes the same declared work. No result is counted twice and no request is resent.
3. (P2) A title that had one distinct evidence-backed follow-up with zero additions rotates out until material new evidence appears (9A, MG-3609). A rename, retry, worker change or private step does not reset the allowance.
4. (P2) Several experiments run within declared CPU, worker, memory and wall-clock limits. On overload or crash the controller drains workers and restores the last good pointer.

Edge cases: a request without a target card under mg.experiment/1 keeps today's behaviour; a velocity cell without a passing audibility guard (MG-3627) is refused with the cell named; an exact threshold tie is not a crossing; a lost metric makes the run inconclusive.

## Requirements

- FR-1. One controller serves the `midigenesis experiment` command and the `chart.experiment` MCP tool with the same plan, status, cancel and resume behaviour. mg.experiment/1 plans from MG-3605 still run unchanged.
- FR-2. Requests may carry a target card: question, named terms, protections, hidden guards and an optional sound check. Reports list which named terms moved.
- FR-3. Refuse any request that relies on a velocity cell without a passing MG-3627 guard.
- FR-4. Keep one title memory per three-digit ID that records follow-ups and the evidence behind them, and apply the 9A rotation from it.
- FR-5. Serial and parallel execution of the same declared plan give identical results, records and stop reasons.
- FR-6. Resume is idempotent: completed steps are reused from their receipts, pending steps run once, and credit is recorded once.
- FR-7. A candidate is only proposed. Credit and pointer changes happen only after MG-3628 independent acceptance.
- FR-8. Scheduling honours the declared limits. Overload or crash drains workers and restores the last good pointer, keeping failed and partial records distinguishable.
- FR-10. The run record persists one state per run and per title: queued, running, paused, completed, retained or failed. `status` reads it without changing it; `cancel` records a cancel request that the run honours at the next step boundary (state paused, pending steps stay pending); a step that exceeds its declared wall-clock limit is recorded failed with cause `limit.wall_seconds`.
- FR-11. Restart validates before reopening: the plan digest must equal the recorded one (otherwise `experiment.stale_plan`, nothing runs); the parent digests must equal the recorded ones (`experiment.stale_parent`); every reused receipt must still match its recorded digest and its inputs (`experiment.stale_receipt`, the step runs again).
- FR-12. Every title of the run is inspected and reported complete or incomplete from its own records; a process exit code of 0 never marks a title complete. An incomplete title beside a successful one is reported separately with its pending steps.
- FR-13. One writer per title across workspaces: a title lease in the shared catalogue folder (not the workspace) names the holder run and a generation. A second run for the same title is refused (`experiment.lease_held`) while the lease is live; a released or expired lease is taken with the next generation.
- FR-14. Predicates: a verified true condition activates its child; a verified false condition skips it with the supporting result; an unknown condition (unreached, failed, timed out, cancelled or malformed parent) leaves the child unresolved, never skipped. A failure, timeout or malformed request is not a measured loss; only a verified guard refusal satisfies an explicitly declared `refused` predicate.
- FR-15. A recommendation needs the declared required set closed (each required step completed, or skipped by a verified false condition). An unresolved optional step leaves its attribution unknown and never removes a verified primary. A completed control must meet its declared expectation.
- FR-16. The 9A allowance is read from and written to MG-3609 title memory, so it survives restarts: a renamed follow-up on another worker is the same spent route, a resumed interrupted proof does not spend it again, and only a documented new input reopens it.
- FR-9. Offline only: no provider call, no DAW start, no automatic resend. The core stays Qt-free. The 0.90 gate and the scoring rule are unchanged.

- FR-17. Owner decision 147 (relayed by the lead 2026-12-16): every verdict record (result, proposal and credit) carries its rules stamp, currently `128-142+RG7`; the required stamp is configuration (`--rules-stamp`, else `MG_RULES_STAMP`, else `128-142+RG7`), and credit accepts a verdict whose stamp contains every `+` part of it (a superset such as `128-142+RG7+HD1` passes; a subset or no stamp is refused, `experiment.rules_stamp`).

## Success criteria

- SC-1. The same plan run serially and with 4 workers yields byte-identical result records on the fixtures.
- SC-2. A crash drill at every step boundary resumes to the same final record with zero double credit.
- SC-3. The 9A fixtures (interruption, resumed proof, alias on another worker, genuine reopening, zero-addition decision) all give the expected rotation.
- SC-4. Under a limit of 2 workers the controller never runs more than 2; a step that exceeds its declared memory or wall-clock limit is stopped and recorded as failed with the limit named; a forced overload restores the last good pointer.
- SC-6. The 124 drill: interrupted after the two singles and before the joint choice, then resumed with one and with two workers, gives the same dependencies, hashes, ranking and reasons as the uninterrupted serial run.
- SC-7. A changed plan or parent on restart is refused with its named cause; a second workspace for a leased title is refused.
- SC-8. An unknown or failed parent leaves its child unresolved and blocks a recommendation when the child is required.
- SC-5. Every refusal path (missing guard, stale source, lost metric, tie) returns no candidate and a named cause.

## Definitions

- Last good pointer: the run record's reference to the newest step whose receipt is complete and verified.
- Material new evidence (9A): a new verified parent, a new authorized supplied comparison, or a changed bound for that title. A rename, retry, longer budget, worker change or private intermediate is not material.
- Credit: the single record that a title crossed the target, written only after MG-3628 acceptance.

## Assumptions

Dependencies: MG-3605 (experiment command), MG-3626 (target card), MG-3627 (audibility guard), MG-3628 (acceptance), MG-3609 (title memory). Verdict contract (2026-12-16, scoring tip 5f65af654): the controller consumes accept.py's `mg.accept.verdict/1` record: verdict `strict pass`, `retained reference`, `inconclusive`, `pending` or `error`; the final pair under `hashes.final`; the gains as `records[]` against the parent and O, both re-checked above 1e-9 before a strict pass is credited; `sound.decision`; and `rules_stamp`. It replaces the earlier divergence note, which assumed an unbuilt `mg.chart.accept/1`.
