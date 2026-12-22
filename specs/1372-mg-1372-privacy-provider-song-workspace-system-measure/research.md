# Research: Unreported token usage counted at its limit (MG-1372)

Facts read from the worktree head (feat/spec-ahead-1, merged with origin/main 39b9708eaf).

## R1 - Where usage is lost today

- `askProvider` single path (src/orchestration/roles/role.cpp:508-525): `if (resp.usage.reported) { prov.usage... }`;
  nothing is kept for an unreported response.
- `LoopBudgetGuard::send` (role.cpp:56-92): unreported ok turns add `r.maxTokens` to its private `outputTokens_` (the loop
  budget), and only reported usage reaches `usage_`, which `askProvider` copies into the provenance (role.cpp:466-474).
- `Coordinator::account` (src/orchestration/coordinator.cpp:581-607): sums `p.usage.outputTokens` only when reported and
  sets `tokensReported` once; `toJson` writes `tokens_reported`, `input_tokens`, `output_tokens` (coordinator.cpp:1165-1167).
- The workspace provider ledger already charges an attempt without usage at its reservation
  (include/midigenesis/workspace/provider_budget.h:7), so it is an independent record of the same calls.

## R2 - Which limit counts

- **Decision**: the `maxTokens` of the request actually sent: in the single path `req.maxTokens` after the clamps at
  role.cpp:438 and :443; in the loop the clamped `r.maxTokens` of each turn (role.cpp:75). When a request was sent with 0,
  the role's `budget.maxOutputTokens` (never 0 there: role.cpp:437 refuses a zero budget).
- **Rationale**: it is the most the provider was allowed to produce for that call, so the bound is conservative and exact.
- **Replayed loop turns**: `ToolLoopResult::replayedTurns` (include/midigenesis/ai/toolloop.h:119) with `r.usage.reported`
  false add `replayedTurns x req.maxTokens` (the request's clamped limit) and count as unreported (role.cpp:463-474 is
  where replayed usage is folded in today).
- **Alternatives**: the role budget for every call (rejected: overstates after clamps); the provider capability maximum
  (rejected: larger than what was asked).

## R3 - What counts as "sent"

- **Decision**: a call counts unless its failure is one of `ai::failedBeforeSending` (the same test role.cpp:516 and
  LoopBudgetGuard:81 already use). Failed-after-send calls without usage (timeouts, cut streams) count at their limit.
- **Rationale**: a provider may have produced and billed output before the failure.

## R4 - Record shape and old route

- **Decision**: provenance `usage` object gains `unreported_calls` and `output_tokens_bound` only when the count is above
  0; the session `usage` object gains `unreported_calls`, `output_tokens_bound` and `output_tokens_observed` (null) only
  when the session count is above 0. When absent, the reader takes the old route (all reported, or a record from before
  this feature).
- **Rationale**: MG-832/MG-1141 use the same "only when set" rule so earlier records are unchanged (role.cpp:319-320);
  offline sessions and sessions where every sent call reported usage keep byte-identical records; mock sessions whose
  scripted providers report no usage gain the keys, which is the honest record (R7).
- **Alternatives**: always writing the fields (rejected: changes every stored record and pinned outputs).

## R7 - Who reads the records that change

- Mock sessions gain the keys. Readers found at the worktree head: tests/cli/studio/roles/roles_check.cpp and
  tests/cli/studio/provider/studio_provider_check.cpp read `provider_calls` by value; tests/tools/provider_smoke_lib.cpp
  reads `tokens_reported`; src/gui/composer_session.cpp:1259-1268 reads the usage block; no test found compares a whole
  session or provenance `usage` dump from a mock run (tests/core_standalone/fullsong_records_check.cpp:297-299 pins the
  factory wire `usage`, a different record this id does not touch). Frozen evidence records under tests/evidence are
  stored files and are not regenerated.
- **Decision**: add the keys; T002 repeats the search before coding and stops the change if a pinned dump or hash of a
  mock session record is found (then the keys move to a sibling object approved in a new id).

## R5 - Independent comparison

- **Decision**: a pure function `compareUsage(UsageMeasure, IndependentUsage)`; verdicts `agrees` (reported <= figure <=
  bound), `above_bound`, `below_reported`, `not_available` (no figure or a refused label). The figure's source is supplied
  by the caller; this id wires no source into a command (spec Assumptions).
- **Rationale**: the acceptance asks for a comparison "when available"; sources differ per lane (workspace ledger, provider
  usage page, a lane's wire totals), and sibling MG-1336 owns operator reconciliation of paid runs.

## R6 - The planted fault

- **Decision**: `usageMeasureProblems(usageJson)` returns `bound_as_actual` when `unreported_calls > 0` and either
  `output_tokens_observed` is a number or `output_tokens >= output_tokens_bound`; `bound_below_reported` when
  `output_tokens_bound < output_tokens`. A record without the new keys returns no problem.
- **Rationale**: with at least one unreported call of limit >= 1, a correct record always has `output_tokens <
  output_tokens_bound` and a null observed total, so either sign means the bound was written as usage.
