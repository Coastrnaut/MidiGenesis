# Contract: per-role output budget (mg.role_output_budget/1)

API (namespace mg::orch):
- `Result<RoleOutputPlan> planRoleOutputBudget(std::int64_t limit, const std::vector<RoleOutputRequest>&)`.
- `Result<std::vector<RoleOutputRequest>> roleOutputRequestsFromJson(const Json&)` - reads [{role, planned, minimum?,
  enabled?}]; absent minimum = planned (old route).
- `Json roleOutputPlanJson(const RoleOutputPlan&)`; `std::vector<std::string> roleOutputCard(const RoleOutputPlan&)`.
- `class RoleOutputBudgetProvider : ai::ModelProvider` (inner, plan): `send` reserves `req.maxTokens` for `req.role`
  before calling inner.

Card line: `<role>: planned <p>, granted <g> (<status>)` or `... (<status>: <reason>)`.

Guard refusal codes (FailureKind::LimitExceeded unless noted; inner provider not called):
`budget.role_output_bad_request` (maxTokens < 1), `budget.role_output_unknown_role`, `budget.role_output_skipped`,
`budget.role_output_over_grant` (maxTokens > granted), `budget.role_output_exhausted` (maxTokens > remaining).
