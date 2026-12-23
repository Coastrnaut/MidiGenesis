# Contract: ceiling verdict and arm wait (C++ API, mg_core)

```cpp
namespace mg::ai {
struct CeilingVerdict { /* see data-model.md */ };
CeilingVerdict verifyCeiling(const ToolLoopResult& r, const ToolLoopOptions& o, int transportCalls, int reservedRequests);
}
```

- Pure function; no I/O. `pass` iff reasons is empty.
- Attempt text: `... failure=http.429 arm_wait=1500` when set; nothing added when unset.
- With `holdNextAfterRateLimit`, the next `send` on the same `BudgetedProvider` sleeps on its `BudgetClock` until the
  hold ends, records that sleep in `waitBeforeMs`, and sends nothing more for the 429 itself.
