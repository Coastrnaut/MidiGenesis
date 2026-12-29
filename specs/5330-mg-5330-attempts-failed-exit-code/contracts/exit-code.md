# Contract: exit code when every attempt failed

| Case | Error code | Exit before | Exit now |
|---|---|---|---|
| `studio song create --attempts N`, every attempt failed | `studio.song.attempts_failed` | 1 | 5 |
| the plan itself is refused | `studio.song.plan` | 5 | 5 |

Message: "every one of the N attempts failed (see attempts.list); nothing was generated". Error result: `{draft, attempts}`. Both unchanged.
