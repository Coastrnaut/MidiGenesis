# Contract: factory run|interleave --wait-for-reset

```text
factory run ... --auto-usage --wait-for-reset [--reset-poll-minutes 5..120] [--reset-max-wait-hours 1..192]
factory interleave ... --auto-usage --wait-for-reset [the same two options]
```

| Condition | Result |
|-----------|--------|
| flag without `--auto-usage` | exit 2, `cli.usage`, nothing written |
| flag or one of its options on another factory command (rerun included) | exit 2, `cli.usage` |
| one of the two options without the flag, out of range, or an interval longer than the longest wait | exit 2, `cli.usage` |
| the Qt-free program `midigenesis` | exit 7, `factory.route_unavailable` (from `--auto-usage`) |

## Codes

| Code | State | Exit | When |
|------|-------|------|------|
| `cli.usage.weekly_full` | paused, waiting | none while waiting | weekly usage at 100% |
| `cli.usage.five_hour_pause` | paused, waiting | none while waiting | five-hour usage at the pause limit |
| `factory.session_limit` | paused, waiting | none while waiting | an earlier reply named a session limit that has not reset yet; no reading before its reset time |
| `factory.usage_unknown` | paused, waiting | none while waiting | a reading gave no figures; asked again one interval later, or at the time that the reader names (`cli.usage.folder_limit`) |
| `factory.usage_unknown` | paused | 4 | the reader refused for good (suspected model reply, API key); polling stopped |
| `consent.stale` | paused | 4 | usage dropped, consent no longer covers a send |
| `factory.plan_changed` | paused | 4 | usage dropped, `run.json` changed, missing or unreadable |
| `factory.config_dir_changed` | paused | 4 | usage dropped, but the consent now names another login (MG-3911) |
| `cli.usage.extra_usage` | stopped | 5 | a poll reported extra usage |
| `factory.reset_wait_expired` | paused | 4 | the maximum wait passed |
| `factory.pause_file`, `factory.stop_file`, `factory.runner_superseded` | as before | 4, 5, 5 | wait ended |

Output: one JSON line when a wait begins, `{"waiting": CODE, "message": TEXT}`, and one when it ends in a resume,
`{"resumed": true, "message": TEXT}`.

Test seam, accepted only with `--fake-claude`: `--fake-reset-poll-seconds 1..600`, `--fake-reset-max-wait-seconds 1..3600`
(they replace the two limits).
