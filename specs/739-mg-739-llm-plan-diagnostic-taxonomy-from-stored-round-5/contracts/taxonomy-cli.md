# Contract: `corpus.py taxonomy`

```
python -I scripts/experiments/corpus.py taxonomy [--root DIR] [--sources FILE] [--registry FILE] [--p1 FILE|none]
                                                 [--json OUT] [--md OUT] [--check]
```

- Defaults: root = repository; sources = the committed scripts/experiments/corpus_sources.json (also with --root); registry =
  docs/mgl/grammar/diagnostics.json; p1 = docs/lab/p1/RESULTS.md (`none` skips it).
- Without `--json`/`--md`: prints the taxonomy JSON to stdout.
- `--check`: compares the regenerated outputs with the files named by `--json`/`--md`; prints `taxonomy: equal` or
  `taxonomy: differs in <file>`.
- Exit codes: 0 done; 1 `--check` differs; 2 refused (loader refusal, canary found, a listed source absent, registry
  or P1 file missing). A refusal writes nothing and names the record and field, never the canary text.
- Network: none. Spend: 0 USD.
