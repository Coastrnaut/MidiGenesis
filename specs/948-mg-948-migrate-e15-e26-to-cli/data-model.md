# Data model: MG-948

## steps.json (mg.entry.steps/1)

- E15: `root`, `out_dir`, `bin_dir`, `no_binaries`, `help_call`, `units`: [{unit, call, poll}] (poll = the runner's
  record: error, endpoints, samples, achieved_interval_ms, bound_sweeps, ...).
- E26: `arms`: {A|A_repeat|B: {name, steps: [{name, exit_code}], failed_step, bundle: {path, sha256} or null,
  main_checkout_unchanged (B)}}, `control`: {bundles: [{path, sha256}, {path, sha256}]} or null.

## Rows (outputs, as the old scripts)

- E15 unit row: unit, status, exit, endpoints, samples, achieved_interval_ms, bound_sweeps, canary_outputs, counters,
  egress, categories (mock).
- E26 pair census: pair, verdict, content_roots, content_files, identical, identity_rate, mismatches (path, kind,
  offset, pair, entry, stage, lineage), environment; census.json (schema mg.r6.e26.census/1).

## Validation

- E15 recorded reads: MG-909 refusals; required studio keys exit 5 naming key and file.
- E26 bundle refs: sha256 match or `kept_file.hash_mismatch`.
