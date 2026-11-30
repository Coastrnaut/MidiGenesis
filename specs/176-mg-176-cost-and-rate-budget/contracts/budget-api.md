# Contract: budget API (`include/midigenesis/ai/budget.h`)

```cpp
namespace mg::ai {
struct ModelPrice { std::string model; std::optional<double> inputPerMTok, outputPerMTok, cacheWritePerMTok, cacheReadPerMTok; std::string currency = "USD"; };
class PriceTable { public: Result<bool> set(ModelPrice p); std::optional<ModelPrice> find(const std::string& model) const; bool empty() const; };
struct CostEstimate { bool known = false; double amount = 0; std::string currency; std::string reason; };
CostEstimate estimateCost(const TokenUsage& u, const PriceTable& prices, const std::string& model);
std::string formatCost(const CostEstimate& c);          // "0.033000 USD (estimate)" | "unknown (<reason>)"
std::int64_t estimateInputTokensUpperBound(const StructuredRequest& req);

struct BudgetLimits { int maxRequests = 0; std::int64_t maxInputTokens = 0, maxOutputTokens = 0, maxTotalTokens = 0;
                      double maxCost = 0; std::int64_t maxDurationMs = 0; int maxRateLimitRetries = 2;
                      int maxRetryWaitMs = 60000; int requestsPerMinute = 0; };
Result<bool> validateLimits(const BudgetLimits& l);

enum class BudgetDimension { Requests, InputTokens, OutputTokens, TotalTokens, Cost, Duration, Pace };
std::string budgetDimensionName(BudgetDimension d);   // requests | input_tokens | ... | pace
struct OverCapRequest { BudgetDimension dimension; double limit = 0, used = 0, worstCase = 0; int retryIndex = 0; std::string reason; };
using OverCapApprover = std::function<bool(const OverCapRequest&)>;

class BudgetClock { public: virtual ~BudgetClock() = default; virtual std::int64_t nowMs() = 0;
                    virtual bool sleepMs(std::int64_t ms, const std::atomic<bool>& cancel) = 0; };
BudgetClock& steadyBudgetClock();

struct AttemptRecord { ... see data-model.md ... };
struct BudgetTotals { ... };
class BudgetLedger { public: const BudgetTotals& totals() const; const std::vector<AttemptRecord>& attempts() const; std::string summary() const; };

class BudgetedProvider : public ModelProvider {
public:
    BudgetedProvider(ModelProvider& inner, BudgetLimits limits, PriceTable prices, OverCapApprover approver = {}, BudgetClock* clock = nullptr);
    // name/isMock/capabilities forward to inner; send() never throws.
    StructuredResponse send(const StructuredRequest& req) override;
    void cancel() override;               // thread-safe; also cancels inner
    const BudgetLedger& ledger() const;
    const BudgetLimits& limits() const;
};
}
```

## Failure codes (kind `limit_exceeded` unless stated)

| Code | When |
|---|---|
| `budget.requests` / `budget.input_tokens` / `budget.output_tokens` / `budget.total_tokens` / `budget.cost` / `budget.duration` | preflight crossed and not approved |
| `budget.pace` | pace wait exceeds remaining session time |
| `budget.invalid_limits` (kind `invalid_request`) | `validateLimits` failed at send |
| `budget.cancelled` (kind `cancelled`) | cancelled before sending or during a wait |
| inner failure code | the provider's own failure (e.g. `claude.rate_limit_error`); message gains " (rate-limit retries: n of max m)" when retries happened, or the not-retried reason |

Invariants: `ledger().attempts().size()` equals the number of attempts made; `requestsSent` equals the
number of attempts handed to the provider; a mock inner provider keeps `isMock()==true`.
