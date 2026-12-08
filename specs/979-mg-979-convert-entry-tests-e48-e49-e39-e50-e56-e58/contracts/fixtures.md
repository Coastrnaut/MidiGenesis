# Contract: fixtures and registry rows of MG-979

- Per entry `tests/r6/eNN/fixtures/manifest.json` (MG-976 data model, MG-979 additions). Real-shaped rows reference rows
  of `tests/r6/r7/recorded-fixtures.json` with repository-relative D inputs, fixed `--clock` and `--seed`.
- Rows appended, at least one per call kind: E48 catalog, critique check, critique run, critique consistency; E49 catalog,
  mgl fuzz (grammar, uniform, bytes) with off-list capture seeds, mgl roundtrip; E50 catalog, diagnostics --list and
  --explain, mgl validate, mgl repair; E56 snapshot --out, adherence --brief, critique-loop, recorded-corpus cells (I);
  E58 snapshot, metrics, adherence, recorded-corpus cells (I); E39 raw tables written by converted entries on D inputs (I)
  and the committed controls (registered unchanged as D rows).
- Planted only (P): the C29 zero-pairs table, the E32 manifests with and without reason, the E50 raising statistic and
  override runs, the E49 n=300 replies.
- Holdout path text: never committed; no MG-979 check needs it (the old E48 docstring is not carried over).
- Never used: registered-mode outputs, out/r6-holdout, its backup, the sealed briefs, out/experiments run folders, any
  capture seed in `run_seeds`.
