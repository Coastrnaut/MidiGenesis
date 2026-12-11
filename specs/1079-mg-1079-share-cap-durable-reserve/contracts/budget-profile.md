# Contract: budget limits (Qt-free)

- `Result<BudgetProfile> parseBudgetProfile(std::string_view bytes)`; errors `budget.profile_invalid` + field.
- `Status checkDeadline(std::int64_t nowMillis, std::int64_t requestTimeoutMs, std::int64_t campaignEndMillis)`;
  errors `budget.campaign_ended` (now >= end), `budget.deadline_after_end` (now + timeout > end).
- `Status checkShareOpen(const BudgetProfile&, std::string_view share, const std::vector<ShareOpening>&)`;
  `budget.owner_only_share` unless an opening for this share and this profile sha exists.

Tool (real_validation): `--allowance-usd D`, `--budget-profile FILE`; codes `budget.cap_below_spent`,
`budget.over_allowance`, `budget.over_share`, `budget.over_combined`, `budget.deadline_after_end`,
`budget.campaign_ended`, `budget.owner_only_share`, `budget.profile_invalid`, `ab.truncated`, `stage.truncated`.
Optional dispatch field: `budget_profile_sha256` (only with a profile).
