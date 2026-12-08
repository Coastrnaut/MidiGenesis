# Data model: MG-973

- **ConvertedTest**: as MG-970; properties from main (LABELS governance, TIMEOUT 300, PASS `r6_<name>: OK`, no bins
  arguments today; the converted command adds `--mg-evidence` and `--python`).
- **ClaimsRoot**: scratch root, specs (n, weight, family, moves, rule), results (outcome, p_raw, extra), inventory,
  rules copy, frozen.json.
- **DriftStudy**: base lines, edit classes (8) x 40 positions with seeds 20261203+k, benign classes (4) x 40 with seeds
  20261203+8+k; detected, misplaced, alarms.
- **VerdictDriver**: CTest name, check command, planted failing inputs (id, content, expected failure), repository check.
- **ResidualFile**, **AssertionMapRow**, **MutationCase**, **FixtureHashList**: as MG-970/972.
