# Contract: `mg_evidence entry` for E39 (MG-942)

Shared shape from M1 (MG-906 envelope `--json`, exits 0 done, 2 usage, 3 io, 5 validation, 7 refused) plus R1.

| command | arguments | result | exits |
|---|---|---|---|
| `entry describe` | `--entry E39` | mg.entry.describe/1 | 0, 2 |
| `entry analyze` | `--entry E39 --run DIR --mode dry\|registered --root DIR [--test-overrides FILE]` | the E39 result object (written as result.json by the runner); writes curves/<name>.json, curves/<name>.svg, frozen-beside.json | 0 (any outcome), 2 (no --root, unknown stage), 3 (run folder missing), 5 (malformed steps.json, unknown override), 7 (overrides in registered mode) |

## Describe (E39)

constants: CONTROLS, RESULTS, REGISTRY, VALIDATED, FAMILY_TABLE (paths), RESAMPLES 1999 (overridable), LEVELS (six
dimensions, frozen order), FAMILY pattern `C\d\d-R\d+`, ZERO_SIGN 1e-12, NOT_REPRESENTABLE_PENDING {E32: ...},
SUBSTITUTE_TEST {E50: ...}, ZEROS_NOTE, M2_NOTE, SAMPLE_LIMIT 512 and SAMPLE_SEED 20261203 (MG-714 values reported, not
set here); methods: percentile_bootstrap, cluster_bootstrap_ci, wilcoxon_signed_rank_exact, sign_test,
permutation_test; deviations: D1-D5 verbatim.

## Files read (R2, condition 10 classes)

| file | keys | class |
|---|---|---|
| multiplicity_registry.json | families.<id>.members | old default {} / [] kept |
| results/E-NN/result.json | outcome | required by the runner writer; absent -> old reason kept |
| | primary.estimate, primary.p_raw | optional, old default kept |
| results/E-NN/manifest.json | raw_tables, raw_tables."raw.json", raw_tables.not_representable | optional (written only when present) |
| results/E-NN/raw.json | schema, preregistered, skipped, reference, rows[].unit/status/values | written on every path (stats.py write_raw_table / raw_row); old fallback texts kept |
| | rows[].seed, rows[].cluster, failure_value | optional |
| controls/robust.json, fragile.json | raw, frozen_estimate, expected_label | old defaults kept |
| validated_methods.json | methods.cluster_bootstrap_ci.status, .min_clusters | optional |
| family-table.json | families[].members[].id, .adjusted_p | optional (absent table -> `missing`) |

## Studio calls

None. The O10 call-log check expects an empty listing.
