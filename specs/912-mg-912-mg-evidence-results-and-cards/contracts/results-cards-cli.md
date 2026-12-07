# Contract: mg_evidence results and cards (MG-912)

```
mg_evidence results write [--root DIR] [--json]
mg_evidence results check [--root DIR] [--json]
mg_evidence cards fold --studio EXE [--root DIR] [--json]
mg_evidence cards check --studio EXE [--root DIR] [--json]
mg_evidence cards check --summary-only [--root DIR] [--json]
```

- Envelope and exit table: G1's. Verdicts in the outcome (exit 0): results write `written`/`written_with_problems`,
  results check `ok`/`failed`, cards check `ok`/`stale`/`broken`.
- Refusals (Python parity): `--studio` missing (except summary-only) 2; studio program missing 3; renderer failed 3;
  renderer refused 5; index.json missing or wrong schema 3; metric-cards/index.md or the summary missing 3.
- Written: results/registry.json and registry.md (write); results/validity/E-*.json (old ones removed first),
  results/validity/index.json, metric-cards/*.md through the renderer, validity-summary.md (fold). check writes only
  the temporary `<root>/out/validity-check-<pid>` folder and removes it.
- Schemas: docs/cli/schema/evidence-results-write, -results-check, -cards-fold, -cards-check.
