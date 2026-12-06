# Contract: E48 result (MG-804)

| field | meaning |
|-------|---------|
| outcome | support (check passes), contrary (fails), not_estimable (reason) |
| primary | metric, estimate (recall), false_flag_rate, recall {k,n}, false_flag {k,n}, not_checkable {k,n}, thresholds, mde `not_applicable: census` |
| stage2 | arms {stored, mock_faithful, mock_planted, critic} with counts, rates and n, splitter_recall; or {described: false, reason} |
| consistency | per song rows, totals {unchanged, flips, rate}, repeat_identical {k, n} |
| coverage | per unit status (statement ids excluded, items, songs) |
| cost_usd | 0 |
