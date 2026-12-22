// MG-3080 (review RR19-0014): what a recorded session cost, and how sure that number is. Pure and Qt-free: reads a
// SessionAudit, the person's prices and the reservation ceilings the person gives per call; sends nothing, spends
// nothing and reports no saving. A call's cost is known (mock, replay and offline calls at 0 USD; others when the
// person's price and the reported usage give a cost, the same rule as exportAudit's per-call usd), bounded above only
// by a ceiling the person gave for that call, else unbounded. The preflight input estimate is never a ceiling.
#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/core/json.h"

namespace mg::ai {

struct CallCostCell {
    int seq = 0;
    std::string basis;                     // known | upper_bound | unbounded
    std::optional<double> usd;             // the cost when known
    std::optional<double> usdUpperBound;   // usd when known, the ceiling when upper_bound, none when unbounded
};

struct AuditCostReview {
    double usdKnown = 0;
    int callsKnown = 0, callsUpperBound = 0, callsUnbounded = 0;
    int ceilingsUsed = 0, ceilingsUnused = 0;
    std::optional<double> usdUpperBound;   // none when any call is unbounded
    int approvals = 0;                     // 1 when the audit records an accepted score
    std::optional<double> usdPerApproval;  // none at zero approvals or with any unknown cost
    std::string usdPerApprovalReason;      // "" | "no approvals" | "cost unknown"
    std::optional<double> usdPerApprovalUpperBound;
    std::vector<CallCostCell> calls;       // by seq
    // Keys: usd_known, calls_known, calls_upper_bound, calls_unbounded, ceilings_used, ceilings_unused, usd_upper_bound,
    // approvals, usd_per_approval, usd_per_approval_reason, usd_per_approval_upper_bound, calls [{seq, basis, usd,
    // usd_upper_bound}]. Null for every absent number.
    Json toJson() const;
};

// `ceilings`: USD per call seq (the person's budget reservation for that call). Seqs not in the audit are the caller's
// to refuse; here they are ignored.
AuditCostReview auditCostReview(const SessionAudit& a, const PriceTable& prices, const std::map<int, double>& ceilings);

}  // namespace mg::ai
