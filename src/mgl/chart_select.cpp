// MG-3620 amendment 001 (F13 T009): the proposal selector. See include/midigenesis/mgl/chart_select.h.
#include "midigenesis/mgl/chart_select.h"

#include <algorithm>

#include "midigenesis/mgl/chart_identity.h"

namespace mg::chart {
namespace {

struct Verdict {
    std::string reason, link, member, check;
};

const Json* phraseOf(const Json& report, const std::string& id) {
    if (!report.isObject() || !report["phrases"].isArray()) return nullptr;
    for (const auto& p : report["phrases"].asArray())
        if (p["id"].isString() && p["id"].asString() == id) return &p;
    return nullptr;
}

// The first verdict check (decision 128) a member does not pass; "" when it passes. A missing phrase or check is unknown.
std::string memberFailure(const Json& report, const std::string& id) {
    const Json* p = phraseOf(report, id);
    for (const auto& name : identityChecks()) {
        if (!identityCheckBlocks(name)) continue;
        if (!p || !(*p)["checks"].isObject()) return name;
        const Json& st = (*p)["checks"][name];
        if (!st.isString()) {
            if (name == "denominators") continue;  // song-wide, not per phrase: judged by the report status
            return name;
        }
        if (st.asString() != "pass") return name;
    }
    return {};
}

Verdict judge(const ProposalInput& in) {
    const Json& r = in.identity;
    if (r.isObject() && r["links"].isArray())
        for (const auto& g : r["links"].asArray()) {
            if (!g["members"].isArray()) continue;
            for (const auto& m : g["members"].asArray()) {
                const std::string id = m["id"].isString() ? m["id"].asString() : std::string();
                const std::string check = memberFailure(r, id);
                if (!check.empty()) return {"linked_member", g["link"].isString() ? g["link"].asString() : "", id, check};
            }
        }
    const std::string status = r.isObject() && r["status"].isString() ? r["status"].asString() : "unknown";
    if (status == "fail") return {"identity", "", "", r["first_failure"].isObject() && r["first_failure"]["check"].isString()
                                                          ? r["first_failure"]["check"].asString() : ""};
    if (status != "pass") return {"identity_unknown", "", "", ""};
    if (!in.chartDelta || !in.midiDelta || !(*in.chartDelta > kDualGainEpsilon) || !(*in.midiDelta > kDualGainEpsilon))
        return {"no_dual_gain", "", "", ""};
    return {};
}

Json text(const std::string& s) { return s.empty() ? Json() : Json(s); }

}  // namespace

Json selectProposals(const std::vector<ProposalInput>& proposals) {
    std::vector<Verdict> verdicts;
    verdicts.reserve(proposals.size());
    std::optional<std::size_t> best;
    for (std::size_t i = 0; i < proposals.size(); ++i) {
        verdicts.push_back(judge(proposals[i]));
        if (!verdicts.back().reason.empty()) continue;
        if (!best) {
            best = i;
            continue;
        }
        const auto& a = proposals[i];
        const auto& b = proposals[*best];
        const double amin = std::min(*a.chartDelta, *a.midiDelta), bmin = std::min(*b.chartDelta, *b.midiDelta);
        const double asum = *a.chartDelta + *a.midiDelta, bsum = *b.chartDelta + *b.midiDelta;
        if (amin > bmin || (amin == bmin && asum > bsum)) best = i;  // ties keep the earlier proposal
    }
    Json decisions = Json::array();
    for (std::size_t i = 0; i < proposals.size(); ++i) {
        const Verdict& v = verdicts[i];
        const std::string status = !v.reason.empty() ? "unselected" : (best && *best == i ? "selected" : "eligible");
        decisions.push(JsonObject{{"id", proposals[i].id}, {"status", status}, {"reason", text(v.reason)}, {"link", text(v.link)},
                                  {"member", text(v.member)}, {"check", text(v.check)}});
    }
    return JsonObject{{"schema", kSelectionSchema}, {"selected", best ? Json(proposals[*best].id) : Json()}, {"decisions", decisions}};
}

}  // namespace mg::chart
