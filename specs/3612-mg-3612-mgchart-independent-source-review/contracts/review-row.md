# Contract: F05 review and regression outputs

## Review table row (tab-separated, header line first)
Columns in order: id, source, claim, claim_traced, params_and_units, dependencies, state, seed_policy, complexity,
thread_assumptions, existing_part_adapter, tests, untested_claims, disposition, notes. Readers: overlap.py (MG-3614),
the F08 unit table (MG-3615).

## `mg_core_tests catalog_verify_tool defects`
Prints one `defect regression FAILED: <what> (<outcome> <code>)` line per failing check and ends with
`defect regressions: N checks, F failures`; exit 0 only when F = 0. CTest `catalog.f05_defect_regressions` passes on
`defect regressions: [0-9]+ checks, 0 failures`.
