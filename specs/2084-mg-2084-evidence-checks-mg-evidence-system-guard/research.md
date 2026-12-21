# Research: MG-2084 status guard

## Which file holds the status records?

- Decision: the results registry `docs/lab/engineering/rounds/round6/results/registry.json` (`mg.r6.results_registry/1`),
  whose entries already carry `id`, `status` and `reason`; `--status-records FILE` names another file of the same shape.
- Rationale: it is the one committed record of each entry's status (README of the results folder); it is built from
  result files only. Reading it touches no run folder and no holdout.
- Alternatives: reading each run folder's result.json (rejected: the AC says "reading only status records"); a new
  status file (rejected: duplicates the registry).

## How is "paid" recorded?

- Decision: a numeric `provider_spend_usd` above zero on the status record.
- Rationale: the results registry has no spend field today; the offline entries have none, so nothing changes for them.
  A paid run of record adds the field when it is recorded.
- Alternatives: the evidence registry's `cost` class (rejected: that is the planned cost, not the run of record's
  spend; run-all already refuses non-offline costs as `not_run`).

## Current E43/E63 records

- Finding: the results registry records E43 and E63 `not_run` with `reason` null, so by the ledger's definition they are
  not yet sealed by record. Changing the records is outside this feature (records belong to the lead and research);
  reported in the hand-back.

## Where does the guard sit?

- Decision: run-all: after the registry and `--only` are read, before the preflight, the output folder and any entry
  (also on `--resume`); skipped for `--dry-run`. run: after the entry id is validated, before the output folder.
- Rationale: "before any sub-run" and "nothing written".
