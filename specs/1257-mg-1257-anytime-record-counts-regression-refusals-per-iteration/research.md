# Research: MG-1257

## R1 Where to count
- Decision: in the record step, from the run's steps of that iteration (`kind == "recheck"`, `code == orch.recheck.broken`).
- Rationale: the record for iteration i is written after all of iteration i's steps (at the top of iteration i+1 or at
  the finish), so the steps are the single source; no extra counter state.
- Alternatives: a counter incremented at the refusal (duplicated state, easy to drift from the log).

## R2 Planted run
- Decision: the existing mock script `breaking_repair.json` (each repair breaks the satisfied tempo; refused by the
  re-check) and `regressing_repair.json` (refused by selection, not a regression refusal) as the control.
- Rationale: both exist (MG-758/761) and the anytime check pins the script folder at 5 files, so no new script.
