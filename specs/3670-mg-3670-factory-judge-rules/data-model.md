# Data model: MG-3670

- Judgement (`mg.factory.judge/1`) adds: `rule_set` (`judge-400` | `judge-strict`), `constants_sha256`, every guard
  `rule` = `<rule_set>/<code>`, `facts` {bars, seconds, lanes_used, own, doubles, roles {lane: role}, tuning?}.
- Guard `factory.judge.unreadable`: value = error count; verdict per FR-002. Guard `factory.judge.warnings`: value =
  warning count; pass or remark.
- Post record (`mg.factory.post/1`) adds `rule_set` and, under judge-400, `built_with_errors` (count, 0 when none).
- Validation: an unknown rule set is `factory.usage`.
