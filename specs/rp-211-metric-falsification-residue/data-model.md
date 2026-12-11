# Data model: RP-211

| Entity | Fields | Rules |
|---|---|---|
| Residual metric | name, kind, unit, named by, rev12 section | 19 rows; fixed before the run |
| Excluded metric | name, covering entry, reason | 2 named + 103 out-of-scope count |
| Planted case | metric, base A, edit, construct change, expected direction (+/-), independent check, side effects, blind spot | direction from construction only |
| Fixture | metric, A/B, path, sha256, validated (rc 0 by released binary) | hashed before scoring |
| Result row | metric, A, B, B - A, verdict (holds / falsified / undefined), binary sha256, repeat identical (yes/no) | filled after T6 |

State: list `draft` → `hashed` → fixtures `written` → `validated` → results `scored` → `reported`.
