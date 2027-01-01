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
    if (u.uncertain) return OutcomeGroup::UncertainHeld;
    if (r.failure.code == "batch.canceled" || (!u.sent && r.failure.kind == FailureKind::Cancelled)) return OutcomeGroup::Cancelled;
    if (r.failure.code == "batch.expired" || !u.sent || failedBeforeSending(r.failure)) return OutcomeGroup::RefusedBeforeSend;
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
        const auto note = [&](const UnitOutcome& u, OutcomeGroup group, bool last) {
            const auto& f = u.response.failure;
            if (group == OutcomeGroup::UncertainHeld) t.heldFailures.push_back({n, f.kind, f.code, last});
            else if (!u.response.ok && sentButNotProcessed(f.code)) t.notProcessed.push_back({n, f.kind, f.code, last});
        };
        for (const auto& before : it->second->earlier) note(before, classifyUnitOutcome(before), false);
        note(*it->second, g, true);
    }
    t.keptShare = static_cast<double>(t.counts[OutcomeGroup::MusicKept]) / t.denominator;
    return t;
}

std::string outcomeSummary(const OutcomeTally& t, const std::string& one, const std::string& many) {
    const auto kept = t.counts.find(OutcomeGroup::MusicKept);
    const std::size_t held = t.heldFailures.size();
    return std::to_string(t.denominator) + " " + (t.denominator == 1 ? one : many) + " planned, " + std::to_string(kept == t.counts.end() ? 0 : kept->second) + " kept, " +
           std::to_string(held) + (held == 1 ? " earlier or last request" : " earlier or last requests") + " may have been charged.";
}

std::string keptShareText(const OutcomeTally& t) {
    const auto kept = t.counts.find(OutcomeGroup::MusicKept);
    return std::to_string(kept == t.counts.end() ? 0 : kept->second) + " of " + std::to_string(t.denominator) + " kept" +
           (t.mockUnits.empty() ? std::string() : ", " + std::to_string(t.mockUnits.size()) + " of them mock");
}

}  // namespace mg::ai
