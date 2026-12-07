# Contract: `studio stats association`

```text
midigenesis_studio_core studio stats association --params '<json>' [--data FILE] [--method M] [--json]
midigenesis_ws studio stats association ...   (same catalog entry)
```

- Side effect read; no song; exit codes 0 (result), 1 (`studio.stats.oracle_error`), 2 (`studio.usage.params`,
  `studio.usage.data`). Envelope mg.studio.cli/1, `result` = AssociationResult (data-model.md).
- Assembly rules (the parity test applies the same): each block is the stats.py function output named in spec
  FR-002..FR-008 with the given options (defaults: resamples BOOTSTRAP_RESAMPLES, seed BOOTSTRAP_SEED, level 0.95,
  mu 0.0, max_unknown MAX_UNKNOWN_SHARE, min_abs_rho REDUNDANT_RHO); tuples become lists, NaN/inf null.
- overrides: BOOTSTRAP_RESAMPLES, BOOTSTRAP_SEED, MAX_UNKNOWN_SHARE, REDUNDANT_RHO when given another value.
- Examples (executed by the catalog check): `--params '{"method": "spearman", "x": [1, 2, 3, 4], "y": [2, 1, 4, 3]}'`
  exit 0; `--params '{"method": "pearsonish"}'` exit 2.
