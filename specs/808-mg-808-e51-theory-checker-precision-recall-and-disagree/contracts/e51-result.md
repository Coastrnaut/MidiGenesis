# Contract: E51 analysis result

`analyze(ctx) -> dict` (runner contract specs/666-.../contracts/runner-cli.md):
- outcome: support | null | contrary | not_estimable (with reason)
- primary: {metric, per_rule: {rule: {product: tally, verdict}}, controls: {permissive, strict}, mde}
- secondary: {reference: {rule: tally}, kappa: {rule: effect_row}, disagreements: {category: count}, f1, hard_negative_false_alarms}
- coverage: [{unit, status}]
Files in ctx.out_dir (the run's output folder, not committed): per-rule.json, disagreements.json. The committed record holds their data in result.json `secondary.*` (FR-004).
