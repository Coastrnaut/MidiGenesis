# Contract: `studio stats proportion`

```text
midigenesis_studio_core studio stats proportion --params '<json>' [--data FILE] [--json]
midigenesis_ws studio stats proportion ...   (same catalog entry)
```

- Side effect: read; no song needed; exit codes 0 (result), 1 (`studio.stats.oracle_error`: stats.py would raise,
  e.g. OverflowError in binomial_exact), 2 (`studio.usage.params`, `studio.usage.data`).
- Envelope: mg.studio.cli/1 with `result` = ProportionResult (data-model.md).
- Assembly rules (the parity test applies the same):
  - single: wilson(k, n, z) with z = 1.959963984540054 at level 0.95 else `_z(level)`; clopper_pearson(k, n, level);
    binomial_exact(k, n, float(p0)); rule_of_three(k, n); p = binomial p of `alternative`; mde =
    binomial_mde(n, p0, alpha, mde_power) when mde_power is given (note "no test of size n can reject at this power"
    when None, value null).
  - paired: mcnemar_exact(b, c, alt) for the three alternatives; p = the chosen one; paired_risk_difference(a, b, c,
    d, level); mcnemar_odds_ratio(b, c, level).
  - independent: risk_difference(k1, n1, k2, n2, level); fisher_exact(k1, n1 - k1, k2, n2 - k2); p = Fisher p of
    `alternative`.
- overrides: {"POWER_TARGET": {registered 0.8, used mde_power}} when mde_power is not 0.8, else empty.
- Examples (executed by the catalog check): `--params '{"k": 3, "n": 20}'` exit 0;
  `--params '{"k": 3}'` exit 2.
