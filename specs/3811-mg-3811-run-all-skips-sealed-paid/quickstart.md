# Quickstart: MG-3811

All on planted roots. Do not start a full run on the repository to try this.

```text
cmake --build --preset agent-ninja-release --target mg_evidence mg_evidence_poll mg_core_tests
ctest --preset agent-ninja-release -R "^evidence\.run_all_"
```

Expected: `evidence.run_all_skips_sealed`, `evidence.run_all_skips_paid`, `evidence.run_all_named_sealed_refused`,
`evidence.run_all_dependent_of_skipped_not_run` and `evidence.run_all_skipped_counts_reported` pass. Beside them:
`evidence.status_guard_*`, `governance.r6_pipeline_*`, and the journal, self-check, bundle, reproduce and release tests.

## Fail-check

Each test must fail when its rule is taken out. The results are recorded here at implementation.

## Checks run

(filled at implementation)
