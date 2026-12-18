# Contract: `results_complete` (mg_evidence selfcheck, post phase)

Order of rules per summary entry (first match decides; unchanged except rule 5):

1. status not ran/failed/reused: needs a `reason`.
2. no result.json: "<entry>: no result.json".
3. no outcome: "<entry>: result without outcome".
4. outcome not_run / not_estimable: needs a `reason`.
5. **weight census, check or by_construction: complete (no interval or MDE demanded).**
6. no `primary.interval`: "<entry>: result without interval".
7. `primary.mde` null or absent: "<entry>: result without MDE".

Document schema `midigenesis.r6.selfcheck.v1` unchanged.
