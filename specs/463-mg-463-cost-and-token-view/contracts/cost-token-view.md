# Contract: cost and token view (MG-463)

Header: `include/midigenesis/workspace/cost_token_view.h` (mg_core, namespace `mg::ws`). No Qt, no network. Read-only.

```cpp
enum class TokenSource { Reported, ReservedEstimate, None };
enum class CostSource { Estimate, ReservedEstimate, Unknown, None };  // reserved_estimate: no priced usage, the priced reservation counts
enum class CapDimension { Requests, InputTokens, OutputTokens, Cost };
std::string_view tokenSourceName(TokenSource);   // reported | reserved_estimate | none
std::string_view costSourceName(CostSource);     // estimate | reserved_estimate | unknown | none
std::string_view capDimensionName(CapDimension); // requests | input_tokens | output_tokens | cost

struct CostAttemptRow { ProviderAttemptRecord record; AttemptCharge charge; bool open; TokenSource tokenSource; CostSource costSource; };
struct CapRow { std::string scope; CapDimension dimension; bool limited; std::int64_t limit, settled, held; std::optional<std::int64_t> remaining; bool upperBound; };
struct ProviderShare { std::string providerProfile; int attempts; std::int64_t requests, inputTokens, outputTokens, knownCostMicros; int unknownCostAttempts; };
struct CostTokenView { std::string label; bool budgetExists; std::string currency; BudgetLimitValues limits;
                       std::vector<CostAttemptRow> attempts; BudgetUsage totals; std::vector<CapRow> caps; std::vector<ProviderShare> shares; };
struct BudgetPeriod { std::string label; bool exists; std::string source; };

Result<CostTokenView> costTokenView(WorkspaceStore& store, std::string_view label);              // ws.store.*, ws.budget.label
Result<std::vector<BudgetPeriod>> budgetPeriods(WorkspaceStore& store, const std::vector<std::string>& configured = {});
std::string formatCostMicros(std::optional<std::int64_t> micros, std::string_view currency);    // "unknown" | "0.000123 USD"
std::string capText(const CapRow& c, std::string_view currency, int unknownCostAttempts = 0);  // e.g. "session requests: 3 used (1 held) of 10, 7 left"
std::string totalsText(const CostTokenView& v);                   // includes "lower bound" and the unknown count when any
```

Rules: no write; a label with no session budget returns `budgetExists = false` and empty lists; all numbers come from one
read snapshot; unknown costs are never formatted as numbers; cost strings always carry the currency and the word
"estimate" in `capText`/`totalsText`.
