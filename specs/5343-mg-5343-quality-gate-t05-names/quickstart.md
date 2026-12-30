# Quickstart: MG-5343

After a Release build, from the repository root:

```text
ctest --preset agent-ninja-release -R "^governance\.(quality_gate|quality_gate_negative|r6_repo_check_helpers|repo_check_helpers_shard2|repo_check_helpers_shard3|threat_model|architecture|ledger_validator)$"
```

Expected: all pass. On the test commit two are red: `governance.quality_gate_negative` at `t05_names_registered_tests`, and one of the
three self-test shards at `run/report-shape` and `run/t05-met`.
