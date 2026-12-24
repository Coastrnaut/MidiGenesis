#pragma once
// Cost and token view (MG-463). Contract: specs/463-mg-463-cost-and-token-view/contracts/cost-token-view.md.
// A read-only view of one budget period of the MG-485 durable provider ledger: every recorded attempt with what it
// counts and where each number comes from (tokens reported by the provider, or the worst-case reservation as an
// estimate; cost estimated from the person's prices, or unknown), the remaining caps of the session budget and of each
// role budget, and the share of each provider profile. Charges use the ledger's own attemptCharge/sumUsage, so the view
// can never disagree with admission. Unknown costs are never shown as zero: totals that include one are lower bounds and
// the remaining cost is an upper bound. Everything is computed from stored rows in one read snapshot, so neither a
// restart nor a provider switch can reset it; only an explicit MG-494 renewal opens a new period, and the old one stays
// listed. Costs are estimates: the provider's bill is not known locally. Part of mg_core: no Qt, no network, no writes.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

enum class TokenSource { Reported, ReservedEstimate, None };
enum class CostSource { Estimate, ReservedEstimate, Unknown, None };
enum class CapDimension { Requests, InputTokens, OutputTokens, Cost, TotalTokens };  // MG-4354: the last only in capsUnderLimits
std::string_view tokenSourceName(TokenSource s);   // reported | reserved_estimate | none
std::string_view costSourceName(CostSource s);     // estimate | reserved_estimate | unknown | none
std::string_view capDimensionName(CapDimension d);  // requests | input_tokens | output_tokens | cost | total_tokens

struct CostAttemptRow {
    ProviderAttemptRecord record;
    AttemptCharge charge;  // what the attempt counts against its budgets (MG-485 rule)
    bool open = false;     // reserved or dispatched
    TokenSource tokenSource = TokenSource::None;
    CostSource costSource = CostSource::None;
};

struct CapRow {
    std::string scope;  // "session" or the role name
    CapDimension dimension = CapDimension::Requests;
    bool limited = false;
    std::int64_t limit = 0;
    std::int64_t settled = 0;  // charges of settled attempts (known costs only for the cost dimension)
    std::int64_t held = 0;     // charges of open attempts
    std::optional<std::int64_t> remaining;  // limited only: max(0, limit - settled - held)
    bool upperBound = false;                // cost dimension with a counted unknown cost
};

struct ProviderShare {
    std::string providerProfile;
    int attempts = 0;
    std::int64_t requests = 0, inputTokens = 0, outputTokens = 0, knownCostMicros = 0;
    int unknownCostAttempts = 0;
};

struct CostTokenView {
    std::string label;
    bool budgetExists = false;
    std::string currency;
    BudgetLimitValues limits;
    std::vector<CostAttemptRow> attempts;  // creation order
    BudgetUsage totals;
    std::vector<CapRow> caps;              // session dimensions first, then each role budget in creation order
    std::vector<ProviderShare> shares;     // sorted by profile id
};

struct BudgetPeriod {
    std::string label;
    bool exists = false;  // a session budget with this label is stored
    std::string source;   // renewal | stored | audit | configured (the first one that named it)
};

// Errors: ws.budget.label (empty or longer than 64 bytes), ws.store.*.
Result<CostTokenView> costTokenView(WorkspaceStore& store, std::string_view label);
// Labels named by provider audit rows, budget.renewed events (from and to) and `configured`, sorted and de-duplicated.
Result<std::vector<BudgetPeriod>> budgetPeriods(WorkspaceStore& store, const std::vector<std::string>& configured = {});

// MG-4354: the session's caps of `v` under limits that are kept outside of the record (0 = none): requests, tokens in and out
// together, and cost. The record itself holds and gets no limit.
struct OutsideLimits {
    std::int64_t requests = 0, totalTokens = 0, costMicros = 0;
};
std::vector<CapRow> capsUnderLimits(const CostTokenView& v, const OutsideLimits& l);

// "unknown" for nullopt, else the exact decimal of the micro-units with the currency, e.g. "0.000123 USD", "1.50 USD".
std::string formatCostMicros(std::optional<std::int64_t> micros, std::string_view currency);
// One line per cap, e.g. "session requests: 3 used (1 held) of 10, 7 left" or "session cost: no limit (2.50 USD estimate
// used, 1 attempt with unknown cost)".
std::string capText(const CapRow& c, std::string_view currency, int unknownCostAttempts = 0);
// Totals line; says "lower bound" and how many attempts have an unknown cost when any.
std::string totalsText(const CostTokenView& v);

// MG-2520: three-way attribution of a period's counted cost by each attempt row's cost source: reported usage
// (`estimate`), the reservation's worst case (`reserved_estimate`), and attempts with an unknown cost (counted, never
// zero); released rows (`none`) count nowhere. The denominator is the completed attempts (state completed, no failure);
// the cost per completed attempt is floor((reported + reservation) / completed), a lower bound when any counted row has
// an unknown cost, and absent with no completed attempt. Pure; reads the view only.
struct CostAttribution {
    std::int64_t reportedMicros = 0, reservedMicros = 0;
    int reportedAttempts = 0, reservedAttempts = 0, unknownAttempts = 0, completed = 0;
    std::optional<std::int64_t> perCompletedMicros;
    bool lowerBound = false;
    std::string line;
};
CostAttribution costAttribution(const CostTokenView& v);

}  // namespace mg::ws
