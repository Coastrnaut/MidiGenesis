# Quickstart: MG-3925

Build `mg_core_tests`, `mg_evidence`, `midigenesis` and `midigenesis_studio_core`, then:

```
ctest --preset agent-ninja-release -R "^evidence\.run_all_(reproduce_nothing_compared|skipped_counts_reported)$" --output-on-failure
```

Expected: `run_all_skips_nothing: OK` (every entry skipped: nothing_compared, exit not 0, 0 compared entries stated) and
`run_all_skips_counts: OK` (one compared entry: reproduced, exit 0).
