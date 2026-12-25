# Contract: ceiling verdict and arm wait (C++ API, mg_core)

```cpp
namespace mg::ai {
struct CeilingVerdict { /* see data-model.md */ };
CeilingVerdict verifyCeiling(const ToolLoopResult& r, const ToolLoopOptions& o, int transportCalls, int reservedRequests);
}
```

- Pure function; no I/O. `pass` iff reasons is empty.
- Attempt text: `... failure=http.429 arm_wait=1500` when set, `arm_wait=0(no retry-after)` when the 429 named no wait;
  nothing added when unset.
- With `holdNextAfterRateLimit`, the next `send` on the same `BudgetedProvider` sleeps on its `BudgetClock` until the
  hold ends, records that sleep in `waitBeforeMs`, and sends nothing more for the 429 itself. A cancelled wait sends nothing
  and keeps the hold for the send after it. A hold that ends after the session time limit is refused at once with
  `budget.pace`, nothing sent.
- **Library only** (2026-12-25): no command, studio action or MCP tool calls `verifyCeiling` or sets
  `holdNextAfterRateLimit`. The product's tool loops have no independent transport count, and the paid-run driver stops its
  lane after a failure. A person meets neither of them today; an experiment arm that wants them needs its own id.
