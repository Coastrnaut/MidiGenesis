# Data model: MG-1052

- Trace `trace.tsv`: `# schema mg.candidate_trace/1`, then tab rows: `candidate <sha>`, `removed <path> present|absent`,
  `path_removed <dir>`, `python_hidden yes|no`, `limit <text>`, `selection label:tier_gate|regex:<r>`,
  `step configure|build|test <exit code|not_run>`, `tests <passed> <failed> <not_run>`.
- Critical groups `tools/release/critical_mutations.tsv`: `# schema mg.critical_mutation_groups/1`, header
  `group	note`; unique group ids.
- Targets `tools/release/performance_targets.tsv`: `# schema mg.performance_targets/1`, header
  `kind	step	target_seconds	note`; unique (kind, step); target a positive number.
- Retired `tools/release/retired_tests.tsv`: `# schema mg.retired_tests/1`, header `name	reason`; reason required.
- Inputs read: MG-1009 `coverage-mutation.tsv` (`# schema mg.coverage_mutation/1`, group, killers, status, detail),
  `summary.tsv` (`# schema mg.timing_summary/1`, side ... kind step count median ...), CTest `--show-only=json-v1`
  listings.
- Result: final line `candidate-checks <mode>: status=<s> ...`, report file with one line per finding.
