# Contract: budget notice (MG-1371)

```cpp
// include/midigenesis/ai/toolloop.h
// callsLeft >= 1. tokensLeft: nullopt = no output budget; -1 = unknown (usage not reported).
struct BudgetNoticeCounts { int callsLeft; int callLimit; std::optional<long long> tokensLeft; };
struct ToolLoopOptions { ...; std::function<std::string(const BudgetNoticeCounts&)> budgetNotice; };  // unset = byte-identical requests
```

In `runToolLoop`, after the tool results of iteration i are collected and before `req.turns.push_back(results)`:
`if (opts.budgetNotice && maxIterations - i >= 1) results.text = opts.budgetNotice({maxIterations - i, maxIterations, tokens})`.
Never on the first request, never on the MG-1101 final turn, never on the system prompt,
never on a request that answers a pause. No product caller sets it: the sentence waits for the owner.
