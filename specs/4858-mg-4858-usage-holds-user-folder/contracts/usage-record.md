# Contract: refusals

| Code | When | Batch | Message holds |
|---|---|---|---|
| `cli.usage.extra_usage` | unchanged | stop, exit 5 | end of the hold |
| `cli.usage.state_unreadable` | the record, or an old record not yet taken over, can't be read; or a takeover can't be stored | pause, exit 4 | the file, the reason |
| `cli.usage.state_missing` | the record is missing or was made anew, although earlier calls were made, and no reading has succeeded since | pause, exit 4 | the file; nothing is sent until the usage was read; typed figures don't replace the reading; how to read it |

Order: takeover, unreadable, extra usage, missing.
Test seams: `setOldUsageFolder(dir)`; `MG_TEST_USAGE_OLD_DIR` with the planted stand-in and `MG_TEST_USAGE_SHARE_DIR` only.
