# Data model: MG-679

`registry.json`: `{schema: "mg.r6.results_registry/1", experiments: "docs/lab/round6/experiments-r6.md",
entries: [Row], problems: [string]}`.

Row: `{id, title, weight, family, claims: [..], moves: [..], status, outcome, estimate, interval, p_raw, mde, reason,
of_record, result_sha256, manifest_sha256}`; values null when absent. Status in {not_run, not_estimable, run}.
