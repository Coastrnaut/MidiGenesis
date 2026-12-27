# Contract: stop-rule additions (extends specs/761-mg-761-stop-rules-and-anytime-quality-curve/contracts/stop-rules.md)
Check order: satisfied, budget_requests, budget_seconds, budget_cost, budget_evaluations, fixed_point*, revision_cap*,
patience, max_iterations, cancelled (* only when enabled). Invalid options refused with orch.auto.loop.options:
revision_cap outside 1..64 or above max_iterations; fresh_samples without evaluation_budget.
