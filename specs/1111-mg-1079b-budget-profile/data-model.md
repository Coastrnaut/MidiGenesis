# Data model: MG-1079b

The shapes are MG-1079's `specs/1079-mg-1079-share-cap-durable-reserve/data-model.md` (BudgetProfile
`mg.budget_profile/1`, ShareOpening `mg.share_opening/1`). Slice B adds:

| Item | Rule |
|------|------|
| combined_cap_usd | additionally <= the compiled combined cap (1000 USD) |
| shares.*.owner_only | boolean, required |
| key_labels | each follows the key-ring label rule; no duplicates |
| profile SHA-256 | lower-case hex SHA-256 of the file bytes as read |
| ShareOpening.schema | `mg.share_opening/1` (each line carries it) |
| ShareOpening.quoted_utc / recorded_utc | `YYYY-MM-DDTHH:MM:SS[.mmm]Z` |
| Profile share file | `budget-<profile_id>-share-<share>.jsonl` beside the key-ring ledger (RC1 line format) |

State: a share of a profile is `closed` (owner-only, no matching opening), `open` (owner-only with an opening naming
this share and this profile SHA-256) or `ordinary` (not owner-only). Editing the profile changes its SHA-256 and closes
every owner-only share again.
