# Contract: budget notice (MG-1371)

```cpp
// include/midigenesis/ai/toolloop.h
struct ToolLoopOptions { ...; bool budgetNotice = false; };  // MG-1371: off = byte-identical requests
// Pure; used by runToolLoop and the test. callsLeft >= 1. tokensLeft: nullopt = no output budget;
// -1 = unknown (usage not reported).
std::string budgetNoticeLine(int callsLeft, int callLimit, std::optional<long long> tokensLeft);
```

In `runToolLoop`, after the tool results of iteration i are collected and before `req.turns.push_back(results)`:
`if (opts.budgetNotice && maxIterations - i >= 1) results.text = budgetNoticeLine(maxIterations - i, maxIterations, tokens)`.
Never on the first request, never on the MG-1101 final turn, never on the system prompt.
