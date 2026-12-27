# Research: Paid block end check (MG-1333)

All facts below were read from the code at the worktree head (feat/spec-ahead-1, merged with origin/main 39b9708eaf).

## R1 - What is the "paid block" in the product?

- **Decision**: one factory run folder (`midigenesis factory plan|run|rerun --run DIR`).
- **Rationale**: owner decision 201 makes the factory the paid batch driver; its plan (`run.json`) is what consent
  approves (`planSha256`, factory.h). The research end check list (rc1-supplement block checks K01..K15, at 201f05e57)
  was written for real_validation lines, a test tool under tests/tools, not product code.
- **Alternatives**: checking real_validation run folders (rejected: test tool, Qt-based, retired lane); checking the studio
  workspace database (rejected: paid batches do not write their attempts there).

## R2 - Registered options: what is compared?

- **Decision**: per attempt record: `label` = pin `label`; `route_assigned` = pin `arm.route`; `route_match` true;
  `seed` and `request_sha256` = the pin row of that cell (`planRun`, factory_run.cpp:195-196); `route_identity` equal for
  every attempt of the block (one flag set, research K01 "same flags"), and equal to `envelope.json`'s flags when that
  file exists (`writeRunEnvelope`, factory_run.cpp:883-897).
- **Rationale**: these are the fields the runner copies from the plan into each record before the send (factory_run.cpp:
  703-711), so a mismatch means the send used other settings than the approved plan.
- **Alternatives**: re-deriving request texts from the pool (rejected: needs brief contents; the hash is enough).

## R3 - Attempts and tally: independent of the runner's summary

- **Decision**: walk `cells/<cell>/attempt-<k>/` on disk for every planned cell (same layout as `attemptDir`,
  factory_cells.cpp:18); the last attempt's `record.json` state (and `recovery.json` when the record still says sending,
  as `cellStates` does, factory_run.cpp:400-438) gives the tally. Then compare with the runner's own `status.tsv` rows
  (`writeStatusTsv`) and with `events.log`: every `start` line has an `end` line or a recovery `uncertain` line for the
  same cell and attempt.
- **Rationale**: `runStatus` recomputes counts from the same folders, so comparing with it would not be independent; the
  runner-written `status.tsv` and `events.log` are the runner's checkpoint summary (K04) and can disagree with the folders.
- **Alternatives**: reading `status.json` counts (rejected: `status.json` holds the run state only; counts are computed).

## R4 - Model pin

- **Decision**: `model_served` must equal `model_pinned` (MG-3798); a record without `model_pinned` is compared with the
  pin's `arm.model` (old route). `mock` true in a non-mock arm fails.
- **Rationale**: research K03; MG-3798 added the pin field later, so older blocks need the old route.

## R5 - Artifact hashes, hash-only

- **Decision**: for every ended attempt with `reply_sha256`, `sha256File(reply.txt)` must equal it; with
  `joined.resolved` true, `sha256File(joined.txt)` must equal `joined.sha256`. A replied or held-with-reply attempt
  without `reply_sha256` fails. Files are opened only by `sha256File`. When MG-1373 lands, an attempt recovered from its
  output receipt carries the receipt's `reply_sha256` in `recovery.json`; this check then compares with that value.
- **Rationale**: "songs hash checked hash-only" (source unit R-IDEA-43902) and the planted fault "check opening song
  contents instead of hashes"; the swapped-output plant keeps the count but changes per-cell hashes.

## R6 - Running while a runner is alive

- **Decision**: refuse with `factory.runner_busy` when `runnerAlive(runDir, now)` is true; a dead runner's lock is only
  read, never removed (the next `factory run` recovers it).
- **Rationale**: a block that is still sending has not ended; taking or freeing the lock would change the block.

## R7 - Exit codes and output

- **Decision**: 0 all pass; 5 any check fails (report printed first, as `kit fidelity` does with exit 5); 2 usage error or
  `factory.run` (not a run folder) or `factory.runner_busy` or `factory.endcheck_out`.
- **Rationale**: matches existing factory CLI conventions (`factory state` exits 5 on a record problem).
