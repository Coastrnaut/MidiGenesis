# Contract: role tool lineage and missing operations (MG-2464)

## Run JSON (per role, added keys)
```json
{"proposals":[{"tool":"song.propose","candidate_revision":"rev_...","candidate_branch":"draft/...",
  "lineage":{"recorded":true,"call_index":2,"noop":false,
             "tracks":[{"track":3,"name":"Bass","change":"changed"}]}}],
 "missing_operations":[{"tool":"harmony_progression","reason":"not_in_role_set","calls":1}]}
```
A record without `lineage` reads as `{"recorded":false,"tracks":[]}`; one without `missing_operations` reads as `[]`.

## Diagnostics
- `mcp.roletools.song_mismatch`: the propose call's base revision does not belong to the bound song. Returned to the model as a tool error; nothing is staged.

## Invariants
- The role's offered tool list is identical before and after the report.
- Under `statistics_only` the lineage lists track ids and names only.
- No provider call is made by any of this; tests use scripted mocks.
