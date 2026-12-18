# Data model: MG-3635

See include/midigenesis/workspace/experiment_monitor.h for the field list of RunRow, ChoiceRow, RevisionNode,
EvidenceLink, DiffLine, PointerState and RunDetail (spec Key Entities).

## Run states

queued, running, paused, completed, retained, failed. Review runner: an explicit `state` in `result.json` wins;
otherwise derived from `stop` and `decision` (`runState`). No `result.json` -> queued. Lifecycle controller: the
explicit `state` of `run.json`.

## Run identity

- Review runner: `experiment.json` `run_id` (32 lowercase hex).
- Lifecycle controller (no `experiment.json`, has `run.json` with schema `mg.experiment.run/1`): derived id = first 32 hex
  of SHA-256 of the folder name.

## Pointer transitions (rollback)

(revision R, generation g, prior [.., P]) -> (revision P, generation g+1, prior [..]) only when the current generation
equals the one the panel read and P has a verified revision record; journal line {op: rollback, prior, proposed}
appended before the atomic replace.
