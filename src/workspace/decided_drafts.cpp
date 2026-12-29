// MG-2901. Contract: specs/2901-mg-2901-additions-mg-561-pcps/contracts/decided-drafts.md.
#include "midigenesis/workspace/decided_drafts.h"

#include <algorithm>
#include <limits>
#include <set>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/merge_numbers.h"
#include "midigenesis/workspace/revision_graph.h"
#include "midigenesis/workspace/storage_budget.h"

namespace mg::ws {
namespace {

bool waits(const SessionProposalRecord& p) { return p.status == "staged" || p.status == "restaged"; }

// The version that a scope text "<prefix><version> ..." names.
std::optional<RevisionId> namedIn(const std::string& scope, const std::string& prefix) {
    if (scope.compare(0, prefix.size(), prefix) != 0) return std::nullopt;
    const std::string rest = scope.substr(prefix.size());
    auto id = RevisionId::parse(rest.substr(0, rest.find(' ')));
    return id.ok() ? std::optional<RevisionId>(id.value()) : std::nullopt;
}

}  // namespace

Result<DecidedDrafts> decidedDrafts(StoreReader& rd) {
    using R = Result<DecidedDrafts>;
    auto graph = RevisionGraph::load(rd);
    if (!graph.ok()) return graph.error();
    const std::vector<RevisionRecord> versions = graph->records();
    std::map<RevisionId, const RevisionRecord*> byId;
    for (const auto& r : versions) byId[r.id] = &r;
    auto decisions = rd.decisions(static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()));
    if (!decisions.ok()) return decisions.error();
    std::set<RevisionId> promotions;
    for (const auto& d : decisions.value())
        if (d.kind == DecisionKind::Promote && d.resultRevision) promotions.insert(*d.resultRevision);
    auto events = rd.events(1000000);  // newest first
    if (!events.ok()) return events.error();

    DecidedDrafts out;
    auto rejected = currentlyRejectedCandidates(rd);
    if (!rejected.ok()) return rejected.error();
    out.rejected.insert(rejected->begin(), rejected->end());
    for (auto e = events->rbegin(); e != events->rend(); ++e) {  // oldest first
        if (e->kind != "revision.committed") continue;
        auto parsed = Json::parse(e->payload);
        const auto damaged = [&] { return R::fail("ws.decided.damaged", "the record of version " + e->subject.value_or("?") + " can't be read"); };
        if (!parsed.ok() || !parsed->isObject()) return damaged();
        const Json& j = parsed.value();
        const std::string kind = j["kind"].asString();
        if (kind != "approval" && kind != "merge") continue;
        auto id = RevisionId::parse(j["revision"].asString());
        const auto found = id.ok() ? byId.find(id.value()) : byId.end();
        if (found == byId.end()) return damaged();
        const RevisionRecord& version = *found->second;
        const auto take = [&](const RevisionId& draft, bool chosenParts) {
            out.taken[draft].push_back(TakenDraft{version.id, version.sequence, version.branch, version.createdAt, chosenParts});
        };
        if (kind == "merge") {
            if (promotions.count(version.id))
                for (std::size_t i = 1; i < version.parents.size(); ++i) take(version.parents[i], false);
            continue;
        }
        if (j.contains("draft_source")) {
            auto draft = RevisionId::parse(j["draft_source"]["revision"].asString());
            if (!draft.ok()) return damaged();
            take(draft.value(), version.scope.rfind("partial ", 0) == 0);
        } else if (const auto part = namedIn(version.scope, kPartialMergeScope)) {
            if (version.scope.find("; promotion of ") != std::string::npos) take(*part, false);
        } else if (!version.parents.empty()) {
            if (const auto base = byId.find(version.parents.front()); base != byId.end())
                out.unnamed.push_back(UnnamedApproval{base->second->sequence, version.branch});
        }
    }
    return out;
}

int correctDecided(SessionRecord& session, const DecidedDrafts& decided, const BranchId& branch) {
    int changed = 0;
    std::uint64_t newest = 0;  // the newest version that took a waiting draft of this session
    for (auto& p : session.proposals) {
        if (!waits(p) || !p.candidateRevision) continue;
        const auto taken = decided.taken.find(*p.candidateRevision);
        if (taken == decided.taken.end()) continue;
        for (const auto& t : taken->second)
            if (t.branch == branch) {
                p.status = "applied";
                newest = std::max(newest, t.sequence);
            }
        if (p.status == "applied") ++changed;
    }
    for (auto& p : session.proposals) {
        if (!waits(p)) continue;
        if (p.candidateRevision && decided.rejected.count(*p.candidateRevision)) {
            p.status = "rejected";
            ++changed;
            continue;
        }
        const auto base = RevisionToken::parse(p.baseToken);
        if (!base.ok()) continue;
        if (base->sequence < newest) p.status = "withdrawn";
        else if (std::any_of(decided.unnamed.begin(), decided.unnamed.end(),
                             [&](const UnnamedApproval& a) { return a.branch == branch && a.replaced == base->sequence; }))
            p.status = kUnknownProposal;
        else continue;
        ++changed;
    }
    return changed;
}

}  // namespace mg::ws
