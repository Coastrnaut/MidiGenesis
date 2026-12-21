# Contract: `studio bench run` edit_latency (mg.bench.v1, additive)

Every successful report carries `edit_latency` (data-model.md). The field is optional in
resources/bench/bench-report.schema.json so earlier reports stay valid. Merged summaries are unchanged. No combined
figure appears in the block. Failure of an entry: outcome `stage_failed`, `failed_stages` gets `edit_latency/<entry>`.
