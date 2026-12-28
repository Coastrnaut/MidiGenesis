# Data Model: A role's tool loop keeps its time budget

No stored data changes. In-memory values only.

## ProviderBudget (existing, include/midigenesis/orchestration/role.h)
- `maxLoopMillis` (new, int64, default 0): the loop's time budget in ms; 0 = maxMillis x turns of the loop (saturating);
  with maxMillis <= 0 too, no time check. Negative counts as 0.
- `maxMillis` (existing): one request's time; a late answer over it is kept and marked late (MG-832), never a stop.
- `nowMs` (existing): optional clock.

## Loop guard state (LoopBudgetGuard, per loop per run)
- `firstSendMs` (optional int64): clock at the start of the first send in this run; unset until a request is sent.
- `maxLoopMs` (optional int64): the loop's budget as computed at construction; none = no time check.
- Transition: unset --first send--> set; each later send: elapsed = max(0, now - firstSendMs); elapsed >= maxLoopMs -> refuse
  `budget.time` (nothing sent).

## SessionConfig (existing, coordinator.h)
- `roleClockMs` (new, optional std::function<int64()>): copied into each role's ProviderBudget::nowMs when set; empty in the product.
