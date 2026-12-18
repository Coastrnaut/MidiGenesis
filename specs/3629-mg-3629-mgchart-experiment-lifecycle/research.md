# Research: MG-3629 MGChart experiment controller (F20)

Backfilled on 2026-12-18 under the 12-17 rule that every feature needs its spec files. It records the decisions that
the built code on origin/proto/1217 (08098016e) carries: include/midigenesis/workspace/experiment_controller.h,
src/workspace/experiment_controller.cpp, src/cli/lifecycle_cli.cpp. No requirement or number changes.

## R1. One Qt-free controller in the core, one workspace per run

- **Decision**: the lifecycle lives in mg_core (`mg::exper::Controller`, src/workspace). A workspace folder holds one
  run: plan.json, run.json, receipts/, cancel, result.json, proposal.json, credit.json and per-process metrics files.
  `midigenesis lifecycle` and the MCP `chart.experiment` route (src/mcp/cli_parity.cpp) call the same controller.
- **Rationale**: FR-1 needs one behaviour for CLI and MCP; FR-9 needs a Qt-free, offline core; files on disk make resume
  and status (FR-6, FR-10) work across processes.
- **Alternatives considered**: keep the scheduling in scripts/experiment.py. Rejected: the receipts, the lease and the
  crash drills need one deterministic owner, and decision 109 moves logic out of Python.

## R2. Steps are evaluated by an executor; observations are data

- **Decision**: the controller decides; an `Executor` evaluates one step and returns an `Observation` (completed,
  failed, timeout, refused or invalid). The CLI's executor reads `--observations DIR/<input_sha256>.json`.
- **Rationale**: the controller stays offline and testable with planted observations (SC-1..SC-8); a missing
  observation is a failure, never a measured loss (FR-14).

## R3. Receipts make resume idempotent

- **Decision**: one immutable receipt per evaluated step (mg.experiment.receipt/1) with its own digest; run.json is
  rewritten atomically at every step boundary; credit is keyed by title, plan digest and step.
- **Rationale**: a crash at any boundary resumes to the same record (SC-2): a valid receipt is reused, a changed one is
  evaluated again (`experiment.stale_receipt`), and credit is written once.

## R4. Deterministic records, timings elsewhere

- **Decision**: result.json has no timestamps or timings; per-process metrics go to metrics-<n>.json. Workers take steps
  in declared order and results are merged in declared order.
- **Rationale**: serial and parallel runs give byte-identical result records (FR-5, SC-1).

## R5. Worker cap of two, admission by measured headroom (with MG-3630)

- **Decision**: `Limits::maxWorkers` is 1..2 (the review queue's limit), not four. A second worker is admitted only
  with measured CPU, memory, scratch and token headroom; unknown counts as none; QUIET pauses dispatch.
- **Rationale**: the machine runs gates and agent builds beside experiments. The spec's SC-1 names 4 workers; the tasks
  note of 2026-12-16 records the cap of two (MG-3630 admission), and the 124 drill (SC-6) uses one and two workers.

## R5a. The last good pointer (FR-8, SC-4; T014)

- **Decision**: run.json carries `last_good`, the newest step whose receipt was written, read back and verified. It moves
  only after the read-back. A resume restores from it and records `restored_from`. If that receipt no longer verifies,
  it is moved aside and evaluated again, and the restore point falls back to the latest step in declared order whose
  receipt still verifies.
- **Rationale**: the spec's definition names a field of the run record. The receipts already made resume exact; the
  field makes the restore point explicit and testable (`core.experiment_overload`). It sits in run.json only, so
  result.json and proposal.json, which Music's lane reads, keep their bytes.
- **Alternatives considered**: an ordered list of every verified step. Rejected: one pointer meets the definition, and
  declared order gives a deterministic fallback.

## R5b. Limits: timeout and memory

- **Decision**: a step over its declared wall-clock limit is recorded with state `timeout` and cause
  `limit.wall_seconds`; one over its declared peak memory is recorded `failed` with cause `limit.memory`.
- **Rationale**: FR-10 says "failed". `timeout` is the controller's name for that non-completed state, and FR-14 treats
  failed and timeout alike (unknown for predicates, never a measured loss), so nothing downstream differs.

## R6. Title lease in the shared catalogue, 9A in title memory

- **Decision**: `leases/<title>.json` in the catalogue folder (holder, generation, renewed, released) gives one writer
  per title across workspaces (FR-13). The 9A route is read from and written to MG-3609 title memory (FR-4, FR-16), so it
  survives restarts. Amendment 001 adds `credits/<title>.json` in the same catalogue: one credit per title.
- **Rationale**: a workspace-local record cannot stop a second workspace; the catalogue is the shared place both
  already use.

## R7. The controller proposes; acceptance credits

- **Decision**: a candidate is written to proposal.json only. `lifecycle credit` writes credit.json once from an
  mg.accept.verdict/1 `strict pass` whose pair equals the proposal's and whose rules stamp covers the required one
  (FR-17). No pointer is ever moved (the revision store, MG-3632, owns pointers).
- **Rationale**: FR-7 and owner decision 147.

## R8. Guard records from the observation (amendment 001)

- **Decision**: the MG-3627 audibility record is read from the observation (`audibility`, else `detail.audibility`); a
  completed step whose record is not `ok` becomes `refused` with cause `experiment.audibility: ...`.
- **Rationale**: the guard runs in the review pipeline; the controller only reads its record, offline.

## Dependencies and what stays elsewhere

- Tests: plan.md names `mcp.chart_experiment_lifecycle`; the stdio route is covered by `mcp.chart_cli_parity`
  (amendment 002).
- MG-3605: the `experiment` command and mg.experiment/1 plans, which run unchanged (FR-1).
- MG-3609: title memory for the 9A route. MG-3626: the target card. MG-3627: the audibility guard record.
- MG-3628: the acceptance verdict (accept.py, mg.accept.verdict/1). MG-3630: admission and the worker cap.
- MG-3632: the revision store, which owns selection pointers and the correction record. The last good pointer of
  R5a is the run record's restore point, not a selection pointer.
- Thin Python steps (T007) are not part of this feature: amendment 003 moved them to MG-3696. The scripts were moved to
  scripts/experiments/review by decision 109, not thinned here.
