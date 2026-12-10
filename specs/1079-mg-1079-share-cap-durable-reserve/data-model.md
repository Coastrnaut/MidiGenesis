# Data model: MG-1079

## BudgetProfile (`mg.budget_profile/1`)
| Field | Rule |
|-------|------|
| schema | `mg.budget_profile/1` |
| profile_id | 1..64 of `[A-Za-z0-9_-]` |
| combined_cap_usd | six-decimal USD string, > 0 |
| shares | object, 1..8 entries: name (1..32 of `[a-z0-9_-]`) -> {cap_usd (> 0), owner_only (bool)}; sum of caps <= combined_cap |
| end_utc | `YYYY-MM-DDTHH:MM:SS[.mmm]Z` |
| opening_balance_usd | six-decimal USD string, >= 0 (outside the combined cap, as today) |
| key_labels | 1..5 labels (key-ring label rules) |
| ledger_name | file name 1..64 of `[A-Za-z0-9._-]`, no path separators, not `.`/`..` |
| album_bible_max_tokens | optional integer 1024..32000 |

## ShareOpening (`mg.share_opening/1`, one line in the profile ledger, append-only)
share, profile_sha256, owner_quote (1..2000), quoted_utc, recorded_utc.

## Limit report (only with a profile or `--allowance-usd`)
cap_cumulative_usd, allowance_usd (`none` allowed), share_spent_usd, run_spent_usd, run_reserved_usd.

## Reservation states
reserved -> settled (charged actual or worst) | released (failed before sending) | uncertain (kept at worst until a
person resolves through `resolve`).
