// MG-3080: see audit_cost.h. Qt-free, offline, no provider.
#include "midigenesis/ai/audit_cost.h"

#include <algorithm>
#include <cstdint>


namespace mg::ai {

namespace {
Json number(const std::optional<double>& v) { return v ? Json(*v) : Json(); }
}  // namespace

AuditCostReview auditCostReview(const SessionAudit& a, const PriceTable& prices, const std::map<int, double>& ceilings) {
    AuditCostReview out;
    double bounded = 0;
    std::vector<const AuditRecord*> records;
    for (const auto& r : a.records) records.push_back(&r);
    std::stable_sort(records.begin(), records.end(), [](const AuditRecord* x, const AuditRecord* y) { return x->seq < y->seq; });
    for (const AuditRecord* r : records) {
        CallCostCell cell;
        cell.seq = r->seq;
        const std::string cls = redactTelemetryValue(r->providerClass);
        if (cls == "mock" || cls == "replay" || cls == "offline") {
            cell.usd = 0.0;
        } else if (neverSent(*r)) {  // MG-5035: as in the list of calls
            cell.usd = 0.0;
        } else if (r->usage.reported) {
            const auto est = estimateCost(r->usage, prices, billedModel(prices, r->requestedModel, r->model));  // MG-4842
            if (est.known) cell.usd = est.amount;
        }
        const auto ceiling = ceilings.find(r->seq);
        if (cell.usd) {
            cell.basis = "known";
            cell.usdUpperBound = cell.usd;
            out.usdKnown += *cell.usd;
            ++out.callsKnown;
            if (ceiling != ceilings.end()) ++out.ceilingsUnused;
        } else if (ceiling != ceilings.end()) {
            cell.basis = "upper_bound";
            cell.usdUpperBound = ceiling->second;
            bounded += ceiling->second;
            ++out.callsUpperBound;
            ++out.ceilingsUsed;
        } else {
            cell.basis = "unbounded";
            ++out.callsUnbounded;
        }
        out.calls.push_back(cell);
    }
    if (out.callsUnbounded == 0) out.usdUpperBound = out.usdKnown + bounded;
    out.approvals = a.acceptedScoreHash.empty() ? 0 : 1;
    if (out.approvals == 0) {
        out.usdPerApprovalReason = "no approvals";
    } else {
        if (out.callsUpperBound + out.callsUnbounded == 0) out.usdPerApproval = out.usdKnown / out.approvals;
        else out.usdPerApprovalReason = "cost unknown";
        if (out.usdUpperBound) out.usdPerApprovalUpperBound = *out.usdUpperBound / out.approvals;
    }
    return out;
}

Json AuditCostReview::toJson() const {
    Json j = Json::object();
    j["usd_known"] = Json(usdKnown);
    j["calls_known"] = Json(static_cast<std::int64_t>(callsKnown));
    j["calls_upper_bound"] = Json(static_cast<std::int64_t>(callsUpperBound));
    j["calls_unbounded"] = Json(static_cast<std::int64_t>(callsUnbounded));
    j["ceilings_used"] = Json(static_cast<std::int64_t>(ceilingsUsed));
    j["ceilings_unused"] = Json(static_cast<std::int64_t>(ceilingsUnused));
    j["usd_upper_bound"] = number(usdUpperBound);
    j["approvals"] = Json(static_cast<std::int64_t>(approvals));
    j["usd_per_approval"] = number(usdPerApproval);
    j["usd_per_approval_reason"] = Json(usdPerApprovalReason);
    j["usd_per_approval_upper_bound"] = number(usdPerApprovalUpperBound);
    Json list = Json::array();
    for (const auto& c : calls) {
        Json e = Json::object();
        e["seq"] = Json(static_cast<std::int64_t>(c.seq));
        e["basis"] = Json(c.basis);
        e["usd"] = number(c.usd);
        e["usd_upper_bound"] = number(c.usdUpperBound);
        list.push(e);
    }
    j["calls"] = list;
    return j;
}

}  // namespace mg::ai
