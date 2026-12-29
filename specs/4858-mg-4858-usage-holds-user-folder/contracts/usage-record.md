# Contract: refusals

| Code | When | Batch | Message holds |
|---|---|---|---|
| `cli.usage.extra_usage` | unchanged | stop, exit 5 | end of the hold |
| `cli.usage.state_unreadable` | the record, or an old record not yet taken over, can't be read; or a takeover can't be stored | pause, exit 4 | the file, the reason; a stop or an extra-usage hold goes with the file; look at the usage page, then remove it |
| `cli.usage.state_missing` | the record is missing or was made anew, although earlier calls were made, and no reading has succeeded since | pause, exit 4 | the file; nothing is sent until the usage was read; typed figures are not enough; how to read it; nothing else ends it |
| `cli.usage.weekly_stop`, `cli.usage.five_hour_pause` | a refused limit holds (FR-013) | weekly: stop, exit 5; five-hour: pause, exit 4; with `--wait-for-reset` the batch waits; no song is marked | the limit; its reset time, or that it is not known; that typed figures do not end it; how to read the usage |
| `cli.usage.start_record_unwritable` | the lock, the used mark or the record can't be had right before a start | pause, exit 4 | the file, the reason; nothing was started |

Order: takeover, unreadable, extra usage, refused limit, missing.
Last look, after every other check before the start: extra usage, unreadable, refused limit and missing again under the lock, then the used mark and the record.
Test seams: `setOldUsageFolder(dir)`; `MG_TEST_USAGE_OLD_DIR` with the planted stand-in and `MG_TEST_USAGE_SHARE_DIR` only.
