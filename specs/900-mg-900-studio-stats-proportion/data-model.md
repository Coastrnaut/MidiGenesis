# Data Model: `studio stats proportion` (MG-900)

## ProportionParams (closed object; `--params` merged with `--data FILE`)

| field | type | rule |
|---|---|---|
| k, n | integer | single form; 0 <= k <= n <= 10,000 |
| p0 | number | single form; 0 <= p0 <= 1; default 0.5; used as float |
| a, b, c, d | integer | paired form; each >= 0; a + b + c + d <= 10,000 |
| k1, n1, k2, n2 | integer | independent form; 0 <= k1 <= n1, 0 <= k2 <= n2; n1 + n2 <= 10,000 |
| alternative | enum | two-sided, greater, less; default two-sided |
| level | number | in (0, 1); default 0.95 |
| mde_power | number | single form only; in (0, 1); requests the binomial MDE |
| alpha | number | in (0, 1); default 0.05; MDE level |

Exactly one form; keys of two forms, or none, exit 2. Booleans are not counts (exit 2).

## ProportionResult (mg.stats.proportion/1)

Common: `schema`, `form` (single, paired, independent), `alternative`, `level`, `p` (the chosen alternative's p of
the form's test as stats.py returns it; NaN as null), `estimable` (bool), `reason` (string or null),
`overrides` (object; POWER_TARGET when mde_power is not 0.8).

- single: `k`, `n`, `p0`, `estimate` (k / n or null), `wilson` [low, high], `clopper_pearson` [low, high],
  `binomial` {k, n, p0, p_two_sided, p_greater, p_less, reason?}, `rule_of_three` {upper, n, reason?}, `mde`
  {value, power, alpha, p0, n, note} or absent without mde_power.
- paired: `a`, `b`, `c`, `d`, `mcnemar` {p, p_two_sided, p_greater, p_less, b, c, n_discordant}, `risk_difference`
  (effect row), `odds_ratio` (effect row).
- independent: `k1`, `n1`, `k2`, `n2`, `risk_difference` (effect row), `fisher` {table, p_two_sided, p_greater,
  p_less}.

Not estimable: single with n = 0 (reason "no trials"); paired with no pairs (reason "no pairs"); independent with an
empty arm (reason "an arm is empty"). Numbers stay the stats.py ones (NaN as null).
