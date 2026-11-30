# Data model: MG-301

## Report (JSON, schema `midigenesis.final_reconciliation`, version 1)
- `revision`: commit the history summary is pinned to; `plan_count`, `ledger_count`
- `result`: `fail` | `incomplete` | `complete`
- `states`: count per ledger state
- `not_passed`: list of `{id, name, state}` for features that are not passed
- `evidence`: `{passed, checks_verified, logs_verified, real_passes}`
- `real_validation`: list of `{id, scope, state, kinds, note}` for every defined real sub-gate
- `blocked`: list of `{id, name, blocker}`
- `release_hold`: fixed statement (no tag, no release, no publication without separate owner authorization)
- `spec_dirs`: `{round1, round2}` directory counts
- `tags`: tag names present locally (each one is an R8 error)
- `out_of_scope`: `{ids, count, note, states}` for ledger records after MG-301 (Round 3); reported, never reconciled
- `history`: `{revision, commits, attribution_findings, wording_findings}`
- `errors`: list of `{id, rule, message}`; `next_actions`: ordered list of strings
- `quality_claim`: fixed statement that no music-quality claim is made

## Finding
`{id, rule, message}`; rule is one of R1..R10 (see plan). Errors only; owner work is expressed as next actions.
