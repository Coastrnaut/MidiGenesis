# Contract: fixtures and registry rows of MG-976

- Per entry `tests/r6/eNN/fixtures/manifest.json` (data-model.md). Real-shaped rows reference a row id of
  `tests/r6/r7/recorded-fixtures.json` (`mg.recorded_fixtures/1`, MG-975), whose argv uses repository-relative D inputs,
  fixed `--clock` and `--seed`, and declares volatile JSON pointers (default only `environment`).
- Rows appended by this feature, at least one per call kind: E02 cards, reproduce, snapshot, form-score, adherence,
  metrics, lab perturb, mgl ablate; E06 help, info, snapshot file, lock add, edit apply, lab lock-cases (MCP answers are
  planted from one real MCP capture on a dev song when midigenesis_ws_mcp exists at capture time, class D); E17 help,
  snapshot, analyze --all (the existing seams fixture); E29 auto run, auto log, auto log --trace, auto curve; E59 analyze
  --composite, metrics card --all, lab control; E43 validity levels.
- Holdout path text: no committed fixture or source contains it. A test that needs to show that a path under the sealed
  holdout is refused builds the path at run time from the token `@HOLDOUT@`, which the test replaces with the stand-in
  root from tests/r6/holdout (never the real folder) or, for a naming check, with the text assembled from parts.
- Never used: registered mode outputs, out/r6-holdout, its backup, the sealed briefs, any out/experiments run folder.
