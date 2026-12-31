// MG-1611 take comping. See midigenesis/workspace/take_comp.h.
#include "midigenesis/workspace/take_comp.h"

#include <set>
#include <utility>

#include "midigenesis/core/owned_bars.h"
#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/workspace/branch_switch.h"
#include "midigenesis/workspace/content_hash.h"

namespace mg::ws {

Result<TakeComp> TakeComp::start(WorkspaceService& service, std::string_view target, const std::vector<std::string>& takes) {
    if (takes.size() < kMinCompTakes || takes.size() > kMaxCompTakes)
        return Error{"ws.comp.takes", "a comp uses 2..8 takes (" + std::to_string(takes.size()) + " given)"};
    auto t = resolveSwitchTarget(service, target);
    if (!t) return t.error();
    std::vector<CompTake> out;
    std::set<std::string> seen{t->branch.id.str()};
    for (const auto& name : takes) {
        auto h = resolveSwitchTarget(service, name);
        if (!h) {
            const std::string& c = h.error().code;
            if (c == "ws.switch.unknown" || c == "ws.switch.archived") return Error{"ws.comp.take", "take '" + name + "': " + h.error().message};
            return h.error();
        }
        if (!seen.insert(h->branch.id.str()).second)
            return Error{"ws.comp.take", "take '" + name + "' is repeated or is the branch being comped"};
        out.push_back(CompTake{h->branch.name, std::move(h->head)});
    }
    return TakeComp(std::move(t->head), std::move(out));
}

Status TakeComp::pick(std::size_t take, StableId track, int startBar, int bars) {
    if (take >= takes_.size()) return Status::fail("ws.comp.take", "there is no take " + std::to_string(take + 1));
    if (startBar < 0 || bars < 1 || bars > kMaxCompPickBars)
        return Status::fail("ws.comp.range", "a pick starts at bar 1 or later and has 1..1024 bars");
    const Composition& src = takes_[take].head.envelope.score;
    const Track* from = nullptr;
    for (const auto& t : src.tracks)
        if (t.id == track) from = &t;
    Track* to = comp_.findTrack(track);
    if (!from || !to)
        return Status::fail("ws.comp.track", "track " + std::to_string(track) + " is not in " + (from ? "the comp" : "take '" + takes_[take].branch + "'"));
    const Tick s = comp_.timeMap.barToTick(startBar), e = comp_.timeMap.barToTick(startBar + bars);
    const OwnedBars owned = ownedBars(comp_, s, e);  // MG-5404: an early first note goes with its own bar
    std::vector<Note> kept, taken;
    for (const auto& n : to->notes)
        if (n.locked || !owned.contains(n)) kept.push_back(n);
    for (const auto& n : from->notes)
        if (owned.contains(n)) taken.push_back(n);
    fitBesideKept(taken, kept, owned);
    for (Note m : taken) {
        m.locked = false;
        m.id = comp_.allocateId();
        kept.push_back(m);
    }
    to->notes = std::move(kept);
    to->sortEvents();
    keepImportOrigin(comp_, src);  // MG-4036
    picks_.push_back(CompPick{take, track, startBar, bars});
    return okStatus();
}

void TakeComp::edit(Composition edited) { comp_ = std::move(edited); }

std::string TakeComp::contentKey() const { return contentHash(BlobKind::Score, toJson(comp_).dump()); }

Status TakeComp::audition(transport::TransportState& transport, double seconds) {
    const std::string key = contentKey();
    if (auto c = transport.claim(transport::TransportOwner::CandidateAudition, "comp", key, seconds); !c) return c;
    if (auto p = transport.play(); !p) return p;
    auditioned_ = key;
    return okStatus();
}

Result<CommitResult> TakeComp::accept(DocumentBridge& bridge, std::string label) {
    if (!auditioned()) return Error{"ws.comp.not_auditioned", "audition the comp first: it has not been heard as it is now"};
    if (toJson(comp_).dump() == toJson(start_.envelope.score).dump()) return Error{"ws.comp.noop", "the comp equals the song; nothing to accept"};
    std::string reason = "comp: " + label + " (takes";
    for (const auto& t : takes_) reason += " " + t.branch;
    reason += ")";
    auto env = envelopeWithScore(start_.envelope, comp_, reason);
    if (!env) return env.error();
    return bridge.commitEnvelope(std::move(env).take(), ChangeKind::ManualEdit, start_.token.str(), reason, start_.branch.id);
}

}  // namespace mg::ws
