# Contract: fullsong study inputs

```
real_validation fullsong ... [--brief-file PATH --brief-sha256 HEX --brief-id ID --seed N] [--tool-turns N]
```
| case | exit | effect |
|---|---|---|
| brief options partly given | 2 | nothing written |
| bad `--seed` / `--brief-id` / `--tool-turns` | 2 | nothing written |
| `--tool-turns` without `--variant tool_use` | 2 | nothing written |
| missing/unreadable brief, sha mismatch, schema error | 4 | nothing written, nothing sent |
| valid brief | as MG-1127 | `brief.json` copied to `--out` before the first request |

Frozen sentences (study mode, `--check-draft yes`): see spec Clarifications.
