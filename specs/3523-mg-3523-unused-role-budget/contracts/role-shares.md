# Contract: per-role shares of the parallel batch budget (MG-3523)

Qt-free, `midigenesis/orchestration/parallel_roles.h`.

- `ParallelOptions::roleShares` (bool, default false). On: `runParallelBatch` enables shares on the batch's budget for
  the jobs in plan order (refused `orch.parallel.shares` when the budget already granted a reservation or already has
  shares), opens a holder scope for each job's work and ends its share when the work returns.
- `SharedBudget::enableRoleShares(const std::vector<std::string>& keys)` -> Status. Errors `orch.parallel.shares`
  (empty, duplicate key, after a reservation, enabled twice).
- `SharedBudget::ShareHolderScope(SharedBudget&, std::string key)` RAII; nests by restoring the previous holder.
- `reserve` with shares on: refusal `budget.role_share` with a message naming the dimension, the job, its remaining share
  and the request, e.g. "job k2 (tokens): share left 120, request 600; nothing was sent". Total refusals keep their codes.
- `SharedBudget::finishShare(const std::string& key)` -> moves the rest; a second call or an unknown key does nothing.
- `SharedBudget::roleSharesJson(roles)` -> Json block (data-model.md); null when shares are off.
- `SharedBudgetProvider::send`: a `budget.role_share` refusal returns FailureKind::LimitExceeded with code
  `budget.role_share`; the inner provider is not called.
- `BatchReport::roleShares` (optional Json); not part of `digest()`.
- Job outcome: `budget.role_share` -> `budget_exhausted`.
