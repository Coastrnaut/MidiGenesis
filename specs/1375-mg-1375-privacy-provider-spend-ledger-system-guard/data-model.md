# Data model: MG-1375

## Input-growth multiple

| Where | Field | Rule |
|-------|-------|------|
| ToolLoopOptions (toolloop.h) | `int maxInputMultiple = 0` | 0 = off (byte-identical behaviour); 1..64 |
| RoleTaskBudget (role_configuration.h) | `int maxLoopInputMultiple = 0` | 0 or 1..64, else `orch.roleconfig.invalid`; JSON `budget.maxLoopInputMultiple` written only when non-zero, accepted when absent; offline roles must keep 0 |
| RoleToolPolicy (role_tool_session.h) | `inputMultiples` | role id to multiple, from `roleInputMultiples(saved configurations)` |
| ProviderBudget (role.h) | `int maxLoopInputMultiple = 0` | copied by `roleProviderBudget`; passed to the tool loop |
| ToolLoopResult (toolloop.h) | `long long inputSentTokens` | cumulative input counted by the check (0 when off) |

Refusal: `tool.input_growth_exceeded` (FailureKind::LimitExceeded, not retryable), message "it could go past the input limit of <limit> tokens, <multiple> times the first request (used <sent>,
the next request about <next>); nothing more was sent". A run and `studio role run` put "role <title>: " before it and
". The limit is saved with the role in this song" after it.

## OverrunReport (estimate_overrun.h)

```text
OverrunStats { int comparable; int overruns; std::vector<std::int64_t> sizes /*ascending*/;
               std::int64_t largest, median, p95; double meanSize; }
OverrunReport { std::string sessionLabel; OverrunStats input, output; int notComparable; }
Result<OverrunReport> estimateOverruns(const ProviderBudgetLedger&, std::string_view sessionLabel)   // ws.budget.no_session
OverrunReport estimateOverruns(const std::vector<ProviderAttemptRecord>&)                            // pure
```

Comparable: `dispatched && usageKnown && (state Completed || state FailedSent)`. Empty sizes: largest/median/p95 absent in
JSON, frequency "none".

## JSON `mg.budget.overruns/1`

`{"schema", "session", "input": {"comparable", "overruns", "frequency": {"overruns", "comparable", "percent"|null},
"sizes": [...], "largest"|null, "median"|null, "p95"|null, "mean"|null}, "output": {...}, "not_comparable"}`
