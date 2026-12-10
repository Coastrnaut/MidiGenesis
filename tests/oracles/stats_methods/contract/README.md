# Contract cases of mg_oracle_stats_methods (MG-1047)

- `goldens/<method>.json`: hand-worked cases (`{"method", "cases": [{"name", "args", "expect", "tol", "working",
  "published_anchor"}]}`), written before the oracle code. Each case shows its working: exact rational counting
  (sign vectors, binomial coefficients, hypergeometric counts) or the written closed form evaluated to 50 digits.
  Wilcoxon cases with at most 25 non-zero differences also carry `"cross_check": "polynomial"`.
- `planted/<name>.json`: a golden file with exactly one expected field changed and `"planted_field": "<case>.<field>"`;
  the contract requires `--check` to reject it naming that case and field.
- `invalid/<name>.json`: one refused case plus `"expect_exit": 5` and `"expect_field"`; the oracle must exit 5 and
  print `oracle stats methods: <case>: <field>: <reason>`.
- Tolerance classes (declared per field before the first run, never widened): `exact`, `rel:1e-12` (closed forms,
  bisection, square roots), `rel:1e-10` (polynomial-method p values for 26..500 non-zero differences),
  `published:<d>` (absolute half a unit of the d-th decimal of a cited table; none used yet: anchors not reached).
- `manifest.sha256`: sha256 of the LF-normalised text of every case file, sorted by path. After adding or editing a case
  (with the reason in the commit), rewrite it with
  `cmake -DDIR=tests/oracles/stats_methods/contract -DMODE=write-manifest -P tests/oracles/stats_methods/StatsMethodsContract.cmake`.
