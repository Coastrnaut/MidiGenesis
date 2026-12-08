# Contract: fixtures and registry rows of MG-977

- Per entry `tests/r6/eNN/fixtures/manifest.json` (MG-976 data model). Real-shaped rows reference rows of
  `tests/r6/r7/recorded-fixtures.json` with repository-relative D inputs, fixed `--clock` and `--seed`.
- Rows appended, at least one per call kind: E63 lab arm, adherence (also used by E57); E57 lab arm, snapshot, reproduce;
  E52 catalog, theory fixtures generate (S, dev split from a non-registered seed), theory key --batch per estimator, the
  `as` refusal; E31 auto album, auto log, album arc, album relations, album duplicates, catalog without links (blocker);
  E03 catalog, plan set, smf dump --notes, export record; E64 analyze, catalog, metrics card --all, export, smf dump --notes,
  smf write record, lab perturb.
- Planted only (P, "emitter absent"): E31 album links envelopes.
- Holdout path text: never committed; the E03 source-naming check and any E63 path refusal build it at run time from
  `@HOLDOUT@` (stand-in root or text assembled from parts).
- Never used: registered-mode outputs, out/r6-holdout, its backup, the sealed briefs, out/experiments run folders.
