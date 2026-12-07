# Research: MG-902

## D1 Holm and BH order of operations

- Decision: port statement by statement. Holm: rows clamp p with `min(1.0, max(0.0, p))` (Python argument order),
  a stable sort of indices by p, `running = max(running, min(1.0, k * p))` with k = float(m - step); rejection stops
  at the first non-rejected step. BH: walk ranks m..1, `running = min(running, m * p / rank)` (m * p first, then the
  division, as Python evaluates left to right), the cut is the largest rank with `p <= rank * q / m`, rows up to the
  cut are rejected when run.
- Rationale: bit equality; `m * p / rank` and `rank * q / m` differ from algebraically equal forms in the last bit.
- Alternatives: the MG-666 paired_stats.h Holm (rejected: different signature and no BH).

## D2 adjust_families

- Decision: families in sorted id order (std::map over UTF-8 keys equals Python code-point order); confirmatory:
  `raw.get(k)` (missing gives null = not run); exploratory: sorted keys of raw with the prefix. `alpha`/`q` default
  0.05; `correction` echoed.
- Alternatives: none.

## D3 bca_ci

- Decision: port with the MG-899 engine: `share = count(v < est) / len(vals)` as double division of two integers (both
  below 2^53, so exact like Python's int/int); jackknife over groups (units as one-item groups); `num = sum((jm - t) ** 3)`
  and `den = sum((jm - t) ** 2)` through pymath::pow and pySum; `a = num / (6.0 * den ** 1.5)` when den > 0; z0 =
  phiInv(share); adjusted(q) = phi(z0 + (z0 + z) / (1.0 - a * (z0 + z))). The reason rows keep stats.py's texts and
  key sets (bias NaN, acceleration a).
- Rationale: the only new numeric routine; everything else reuses validated MG-899 functions.

## D4 Draw order through the functions

- Decision: core.r7_stats_draw_order records the indices through DrawRecordScope while calling percentileBootstrapCi,
  clusterBootstrapCi and bcaCi on the pinned fixtures (resamples 1000) and compares the first 1,000 with the pins; a
  `bca` pin is added by make_pins.py (stats.bca_ci over the percentile fixture with the recording RandomStream); the
  existing pins stay byte-identical in value.
- Alternatives: keep the raw drawIndices check only (rejected: the plan asks for the order inside the functions).

## D5 Params and files

- Decision: `--registry` and `--p` map to params `registry` and `p`; `p` may be an inline object, a list (list form)
  or a string path; files are read through the same reader as `--data` (unreadable or not JSON: exit 2
  studio.usage.data). Statistics `mean` and `median` map to the MG-899 mean and median.
- Alternatives: separate `--p-file` option (rejected: one name is simpler and matches the plan).
