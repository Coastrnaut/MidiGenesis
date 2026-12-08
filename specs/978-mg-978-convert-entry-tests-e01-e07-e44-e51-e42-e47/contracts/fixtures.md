# Contract: fixtures and registry rows of MG-978

- Per entry `tests/r6/eNN/fixtures/manifest.json` (MG-976 data model, MG-978 additions). Real-shaped rows reference rows
  of `tests/r6/r7/recorded-fixtures.json` with repository-relative D inputs, fixed `--clock` and `--seed`.
- Rows appended, at least one per call kind: E01 catalog, build info, metrics, snapshot, smf diff --what events; E07
  catalog, export with export_report.json, snapshot, smf diff --what notes --drop-report; E44 catalog, validity matrix
  with and without `--engine-family` (the four committed validity-matrix fixtures registered unchanged); E51 catalog,
  theory fixtures generate (S, dev split), theory check, export-notes, recorded reference findings (I); E42 catalog, song
  plan with genre and provider fields on the mock provider, pair-fields step output; E47 catalog, critique counterfactual.
- Planted only (P): the C29 cells, the kappa tables, the class P plan_text bytes (pinned to the old commit), the E42
  registered-mode step run, the E47 run without its raw table.
- Holdout path text: never committed; no MG-978 check needs it (the old E51 and E47 docstrings are not carried over).
- Never used: registered-mode outputs, out/r6-holdout, its backup, the sealed briefs, out/experiments run folders.
