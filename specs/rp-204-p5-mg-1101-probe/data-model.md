# Data model: RP-204 check record

| Entity | Fields | Rules |
|---|---|---|
| Protocol ref | path, commit, blob sha256, order-file sha256 | must match main; a second copy is never kept |
| GO condition | id (G1..G6), text, source, verdict (met / open / blocked), unblocks-on | every CR-24 item has one row |
| Test evidence | script path + sha256, log path + sha256 + mtime (EST), summary lines | only summary/PASS/FAIL lines quoted |
| Grep receipt | command, files, hits, class (mention / value), count of values | values must be 0 |
| Handoff item | id, owner (lead), ask, reason | never applied by research |

State: each GO condition moves open → met (or blocked → met) only with a new source; the record is dated in EST.
