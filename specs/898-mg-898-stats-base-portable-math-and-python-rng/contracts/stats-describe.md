# Contract: `studio stats describe` (MG-898)

`studio stats describe [--json]` on midigenesis_ws and midigenesis_studio_core. No song, no data file, no option.

Result (`mg.studio.cli/1` envelope, command `stats describe`, revision and content_hash null):

```json
{"schema": "mg.stats.describe/1", "source": "scripts/experiments/stats.py",
 "constants": {"BOOTSTRAP_RESAMPLES": 10000, "BOOTSTRAP_SEED": 20261203, "EXACT_LIMIT": 300, "...": "..."},
 "validated_methods": {"exact_mcnemar": "mcnemar_exact", "...": "..."},
 "tolerance": {"closed": 1e-06, "resampled": 0.01},
 "generators": {"bootstrap": "xoshiro256** RandomStream (splitmix64 seeding)",
                "power_permutation_multiverse": "MT19937 random.Random port"}}
```

Constants listed: EXACT_LIMIT, BOOTSTRAP_RESAMPLES, BOOTSTRAP_SEED, ALPHA_TOST, POWER_SEED, POWER_REPS, POWER_TARGET,
DEFAULT_ICC, MULTIVERSE_SEED, MULTIVERSE_LIMIT, MULTIVERSE_RESAMPLES, PERMUTATION_EXACT_MAX, PERMUTATION_FLIPS,
MAX_UNKNOWN_SHARE, REDUNDANT_RHO, DEAD_ZONE_TOL, COVERAGE_TARGET, SIM_SEED, SIM_REPS, SIM_RESAMPLES, SIM_CLUSTER_SIZE.

Exit codes: 0 ok; 2 `studio.usage.args` for extra words or `studio.usage.params` for unknown params; 1 internal.
Side effect: read (reads nothing at all). Values must equal stats.py (checked by governance.r6_stats_parity).
