# Contract: E36 analysis result

`analyze(ctx) -> dict` (runner contract specs/666-mg-666-preregistered-experiment-runner/contracts/runner-cli.md):
- outcome: support | contrary | not_estimable (reason, coverage)
- primary: metric, estimate (violation rate), violations, n_cases, by_type, mde "not_applicable: census ..."
- secondary: roles (census rows), terminal_codes, false_trips {count, n, rate, cases}, provider_calls_per_loop,
  grants, determinism {cases_identical_share, reports_identical}, unmeasured
Files in ctx.out_dir: cases.json (every case of the first seed with its violation).
