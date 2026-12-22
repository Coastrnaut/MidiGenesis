// Outcome tally of planned musical units (MG-2354). See include/midigenesis/ai/outcome_tally.h and
// specs/2354-mg-2354-extends-mg-177-provider-resilience-privacy-provider-consent/contracts/outcome-tally.md.
#include "midigenesis/ai/outcome_tally.h"

#include <set>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/resilience.h"

namespace mg::ai {

std::string outcomeGroupName(OutcomeGroup g) {
    switch (g) {
        case OutcomeGroup::MusicKept: return "music_kept";
        case OutcomeGroup::AnsweredNoMusic: return "answered_no_music";
        case OutcomeGroup::UncertainHeld: return "uncertain_held";
        case OutcomeGroup::RefusedBeforeSend: return "refused_before_send";
        case OutcomeGroup::Cancelled: return "cancelled";
        case OutcomeGroup::NotAttempted: return "not_attempted";
    }
    return "not_attempted";
}

OutcomeGroup classifyUnitOutcome(const UnitOutcome& u) {
    const auto& r = u.response;
    if (r.ok && u.musicStored) return OutcomeGroup::MusicKept;
    if (r.ok) return OutcomeGroup::AnsweredNoMusic;
    if (!u.sent && r.failure.kind == FailureKind::Cancelled) return OutcomeGroup::Cancelled;
    if (!u.sent || failedBeforeSending(r.failure)) return OutcomeGroup::RefusedBeforeSend;
    if (possiblyProcessed(r.failure)) return OutcomeGroup::UncertainHeld;
    return OutcomeGroup::AnsweredNoMusic;
}

Result<OutcomeTally> tallyOutcomes(const std::vector<std::string>& planned, const std::vector<UnitOutcome>& outcomes) {
    auto bad = [](const std::string& m) { return Result<OutcomeTally>::fail("outcome.tally_invalid", m); };
    if (planned.empty() || planned.size() > kMaxPlannedUnits) return bad("a tally needs 1..10000 planned units");
    std::set<std::string> plan;
    for (const auto& n : planned) {
        if (n.empty() || n.size() > kMaxUnitNameBytes) return bad("a planned unit name must be 1..200 bytes");
        if (!plan.insert(n).second) return bad("the planned unit '" + n + "' is listed twice");
    }
    std::map<std::string, const UnitOutcome*> byName;
    for (const auto& o : outcomes) {
        if (!plan.count(o.name)) return bad("an outcome names the unit '" + o.name.substr(0, kMaxUnitNameBytes) + "', which was not planned");
        if (!byName.emplace(o.name, &o).second) return bad("the unit '" + o.name + "' has more than one outcome");
    }
    OutcomeTally t;
    t.denominator = static_cast<int>(planned.size());
    for (auto g : {OutcomeGroup::MusicKept, OutcomeGroup::AnsweredNoMusic, OutcomeGroup::UncertainHeld, OutcomeGroup::RefusedBeforeSend,
                   OutcomeGroup::Cancelled, OutcomeGroup::NotAttempted}) {
        t.counts[g] = 0;
        t.units[g] = {};
    }
    for (const auto& n : planned) {
        auto it = byName.find(n);
        const OutcomeGroup g = it == byName.end() ? OutcomeGroup::NotAttempted : classifyUnitOutcome(*it->second);
        ++t.counts[g];
        t.units[g].push_back(n);
        if (it == byName.end()) continue;
        if (it->second->mock) t.mockUnits.push_back(n);
        if (g == OutcomeGroup::UncertainHeld) t.heldFailures.push_back({n, it->second->response.failure.kind, it->second->response.failure.code});
    }
    t.keptShare = static_cast<double>(t.counts[OutcomeGroup::MusicKept]) / t.denominator;
    return t;
}

}  // namespace mg::ai
