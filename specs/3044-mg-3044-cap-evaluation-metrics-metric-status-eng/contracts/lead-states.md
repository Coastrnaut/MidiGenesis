# Contract: lead states in `studio metrics batch --lead-lane-from MAP`

Table: columns unchanged. A failed lead row's `row_status`:
- `error: melody-track: no_match: --melody-track must name one sounding pitched track` (today's reason, unchanged)
- `error: melody-track: invalid: --melody-track must name one sounding pitched track` (or the `#N` / ambiguous reason)
Scored rows unchanged ("ok"; a missing song has an empty `lead_track`).

Summary (only with a lead map; absent otherwise):

```json
"lead_states": {"mapped": 1, "missing": 1, "no_match": 1, "invalid": 2, "not_looked_up": 0}
```

The five counts add up to `rows`. Catalogue result schema: `lead_states` optional object of five non-negative integers.
