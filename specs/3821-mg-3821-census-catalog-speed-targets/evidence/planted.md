# Planted faults, 2026-12-21 13:45 EST

A temporary build, never committed. Both tests failed, 2 of 2:

| plant | failing lines |
|---|---|
| the census leaves out one line kill of song 2 | `FAIL tally: kills at a line boundary: ran 29 of 30`; `FAIL tally: atomic runs: ran 53 of 54` |
| the catalog check drops its last request | `tally: schema-only requests: ran 154 of 155`; `tally: child programs started once: ran 982 of 983` |

The other three shards passed in the same run.
