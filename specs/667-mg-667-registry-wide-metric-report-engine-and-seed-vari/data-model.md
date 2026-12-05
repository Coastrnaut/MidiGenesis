# Data model (MG-667)

## RegistryReport
- `registry_size` (int): number of registered metric ids at run time.
- `count` (int): number of entries; must equal `registry_size`.
- `entries[]` (registry order): `id`, `family`, `kind` (descriptor|conformance|guard), `value` (0..1 or null when
  unknown), `raw` (spec units or null when unknown), `units`, `confidence` (0..1), `unknown` (bool), `explanation`.
- `interpretation`: always `diagnostic, not quality`.

## BootstrapSettings
- `seed` 20261203, `resamples` 10000, `level` 0.95, `quantile` "type7" (fixed in this feature, echoed in output).

## SeedMetricStats (one per registered metric, registry order)
- `id`, `family`, `kind`, `known` (count), `unknown` (count; known + unknown = N), `mean` (null when known = 0),
  `sd` (sample, n-1; null when known < 2), `ci_low`, `ci_high` (null when known < 2), `unknown_all` (bool, known = 0).
- Validation: values non-finite count as unknown; never 0 for an unknown.

## SeedVariance
- `seeds` [1..N], `realisations[]` {seed, score_hash}, `bootstrap` (BootstrapSettings), `metric_count`, `registry_size`,
  `metrics[]` (SeedMetricStats), `spec` {file, sha256} (added by the studio command), `interpretation`.
- Rules: 1 <= N <= 100; any realisation failure -> error, no partial result.
