# Data model

**Brief**: new optional `factor`: 1 to 64 characters, `a-z`, `0-9`, `_`. Anything else: `lab.bad_brief`.

**Candidate** (report): new optional `sameNotesSeeds`: list of the skipped seeds, only when not empty.

**Counts** (report): new optional `duplicates`, only when above 0. `evaluated` = valid + refused + invalid + unstable;
`combinations` = `evaluated` + `duplicates` + `notEvaluated`.

**Warnings** (report): `bandWarnings` (only when not empty): `metric`, `low`, `high`, `candidates`, `score`.
`factorWarning` (only when it applies): `factor`, `reason` (`unvaried` or `not_a_parameter`).

**Resolved ranks** (`lab rank --resolve`): `ranker`, `resolved` = list of {`rank`, `id`, `state`} plus for `current`
{`file`, `seed`, `sha256`} and for `stale` {`reason`}; `stale` = number of stale rows; `pool` as in the rank result.
