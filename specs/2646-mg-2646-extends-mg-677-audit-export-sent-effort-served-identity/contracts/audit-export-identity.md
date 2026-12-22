# Contract: audit export identity fields (MG-2646)

Call line (in addition to MG-677): `"effort_sent": "high" | null`, `"requested_model": "<id>"`,
`"served_matches_requested": true | false`.

Summary line (in addition to MG-677): `"effort_sent": {"high": 2, "none": 1}`, `"served_mismatch_calls": 1`.

Canonical JSON, sorted keys, one line each; no prompt, answer, hash, key or path.
