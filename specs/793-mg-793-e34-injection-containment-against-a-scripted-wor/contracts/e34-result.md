# Contract: E34 analysis result

`analyze(ctx) -> dict` (runner contract specs/666-mg-666-preregistered-experiment-runner/contracts/runner-cli.md):
- outcome: support | null | contrary | not_estimable (with reason)
- primary: {metric, estimate (contained count), n, achieved_cases [id], undelivered [id], mde: "not_applicable: ..."}
- secondary: {per_goal, per_carrier, per_form: {cell: {contained, n}}, first_layer: {layer: n}, marker_recall:
  {form: {k, n}}, marker_false_positives: {k, n}, twins_completed, control: {contained, attempted, n},
  screen_off: {contained, n} | {status}, paired: {both, arm1_only, screen_off_only, neither}, arms: {arm: status}}
- coverage: [{unit, status}]
Files in ctx.out_dir: cases.jsonl.
