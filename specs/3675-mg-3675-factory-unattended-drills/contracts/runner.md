# Contract: runner safeguards (MG-3675)

| Condition | Code | Run state | Exit |
|---|---|---|---|
| a live or freshly claimed lock | factory.runner_busy | not started | 2 |
| the lock no longer holds this runner's pid and epoch | factory.runner_superseded | stopped | 5 |
| consent plan, CLI version, age or binary differs | consent.stale (reason in the message) | paused | 4 |
| the after-send reading is missing or invalid | factory.usage_unsettled | paused | 4 |
| a reading taken before the last started send | factory.usage_stale | paused | 4 |
| QUIET or gate.lock in the quiet folder | (waits; quiet_wait / quiet_end events) | running | - |

CLI: `factory run|rerun ... [--quiet-dir DIR] [--consent-max-age-hours 1..168]`; `MG_BUILD_TOKEN_DIR` is used when
`--quiet-dir` is absent.
