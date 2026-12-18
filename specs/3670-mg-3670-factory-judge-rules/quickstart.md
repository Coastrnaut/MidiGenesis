# Quickstart: MG-3670

1. Build Release; run `ctest --preset agent-ninja-release -R "^analysis\.factory_judge|^cli\.factory_post$"`.
2. Post a chart with two planted unreadable lines: `midigenesis factory post r.txt --dialect funk --song S --rules judge-400`
   is not held for `factory.judge.unreadable`; the same reply with `--rules judge-strict` is held.
3. Read `attempt-N/post.json`: `rule_set`, `judge.facts.roles`, and for industrial `judge.facts.tuning`.
