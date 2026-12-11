# Contract: budget profile (slice B)

Core (Qt-free, `midigenesis/ai/budget_profile.h`), as MG-1079 `contracts/budget-profile.md`:
- `Result<BudgetProfile> parseBudgetProfile(std::string_view bytes)`: error code `budget.profile_invalid`, message
  starts with the field name (`schema`, `profile_id`, `combined_cap_usd`, `shares`, `shares.<name>`, `end_utc`,
  `opening_balance_usd`, `key_labels`, `ledger_name`, `album_bible_max_tokens`, `json`, `unknown field <name>`).
  The result carries `sha256` of the bytes.
- `Result<std::vector<ShareOpening>> parseShareOpenings(std::string_view ledgerBytes)`: `budget.profile_invalid`,
  field `ledger` with the line number.
- `Status checkShareOpen(const BudgetProfile&, std::string_view share, const std::vector<ShareOpening>&)`:
  `budget.owner_only_share` for a closed owner-only share; `usage.share` (message) for a share not in the profile.
- `KeyRingSession::setHardStop(std::string utc, std::string personText)`: `checkHardStop` uses it when set.

Tool (`real_validation`):
- `--budget-profile FILE` (with `--share NAME`); codes `budget.profile_invalid`, `budget.owner_only_share`,
  `budget.profile_key_label`, `budget.over_share`, `budget.over_combined`, `budget.campaign_ended`,
  `budget.deadline_after_end`.
- Dispatch lines: optional field `budget_profile_sha256` (only with a profile).
- Album-bible stage `AB` output limit: profile `album_bible_max_tokens` or 4096.
