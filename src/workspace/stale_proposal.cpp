// MG-1238 proposal context check (see stale_proposal.h).
#include "midigenesis/workspace/stale_proposal.h"

#include <algorithm>
#include <iterator>
#include <set>
#include <tuple>

#include "midigenesis/core/owned_bars.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/moved_section.h"
#include "midigenesis/workspace/scoped_accept.h"
#include "midigenesis/workspace/selective_merge.h"

namespace mg::ws {
namespace {

int barOf(const Composition& c, Tick t) { return c.timeMap.tickToBar(t).bar; }

// Last bar (0-based) of the context's range, in the head's bars.
int lastBarOf(const Composition& head, const ProposalContext& ctx) {
    return ctx.end > ctx.begin ? barOf(head, ctx.end - 1) : barOf(head, ctx.begin);
}

using ChordKey = std::tuple<Tick, Tick, std::string, int, std::vector<int>, int>;
std::vector<ChordKey> chordsInBar(const Composition& c, int bar) {
    const Tick a = c.timeMap.barToTick(bar), b = c.timeMap.barToTick(bar + 1);
    std::vector<ChordKey> out;
    for (const auto& ch : c.chords)
        if (ch.start < b && ch.start + std::max<Tick>(ch.duration, 1) > a)
            out.emplace_back(ch.start, ch.duration, ch.symbol, ch.root, ch.pitchClasses, ch.bass);
    std::sort(out.begin(), out.end());
    return out;
}

KeySignature keyAtBar(const Composition& c, int bar) {
    KeySignature k = c.key;
    int best = -1;
    for (const auto& kc : c.keyChanges)
        if (kc.bar <= bar && kc.bar >= best) {
            best = kc.bar;
            k = kc.key;
        }
    return k;
}

std::uint32_t tempoAt(const Composition& c, Tick t) {
    std::uint32_t us = 500000;
    Tick best = -1;
    for (const auto& tc : c.timeMap.tempos())
        if (tc.tick <= t && tc.tick >= best) {
            best = tc.tick;
            us = tc.microsPerQuarter;
        }
    return us;
}

// Meter, tempo at the bar start and tempo changes inside the bar (offsets from the bar start).
std::tuple<int, int, std::uint32_t, std::vector<std::pair<Tick, std::uint32_t>>> timeAtBar(const Composition& c, int bar) {
    const auto m = c.timeMap.meterAtBar(bar);
    const Tick a = c.timeMap.barToTick(bar), b = c.timeMap.barToTick(bar + 1);
    std::vector<std::pair<Tick, std::uint32_t>> inside;
    for (const auto& tc : c.timeMap.tempos())
        if (tc.tick > a && tc.tick < b) inside.emplace_back(tc.tick - a, tc.microsPerQuarter);
    std::sort(inside.begin(), inside.end());
    return {m.numerator, m.denominator, tempoAt(c, a), inside};
}

std::set<int> boundaries(const Composition& c) {
    std::set<int> out;
    for (const auto& s : c.sections) {
        out.insert(s.startBar);
        out.insert(s.startBar + s.bars);
    }
    return out;
}

using NoteKey = std::tuple<Tick, Tick, int, int, int>;
std::vector<NoteKey> notesInBar(const Composition& c, StableId track, int bar, const ProposalContext& ctx) {
    std::vector<NoteKey> out;
    // MG-5404: an early first note counts in its own bar, when the proposal goes by that rule.
    const OwnedBars scope = ownedBars(c, ctx.begin, ctx.end, ctx.earlyNotes),
                    one = ownedBars(c, c.timeMap.barToTick(bar), c.timeMap.barToTick(bar + 1), ctx.earlyNotes);
    for (const auto& t : c.tracks) {
        if (t.id != track) continue;
        for (const auto& n : t.notes)
            if (scope.contains(n) && one.contains(n))
                out.emplace_back(n.start, n.duration, n.pitch, n.velocity, static_cast<int>(n.articulation));
    }
    std::sort(out.begin(), out.end());
    return out;
}

}  // namespace

const char* contextKindName(ContextKind k) {
    switch (k) {
        case ContextKind::Chords: return "chords";
        case ContextKind::Key: return "key";
        case ContextKind::Meter: return "meter";
        case ContextKind::Form: return "form";
        case ContextKind::Scope: return "scope";
        case ContextKind::Track: return "track";
    }
    return "chords";
}

ProposalContext contextOf(const Snapshot& base, const edit::ScopedProposal& proposal, std::vector<StableId> readTracks) {
    ProposalContext c;
    c.baseRevision = base.revision.id;
    c.baseToken = base.token.str();
    c.scopeTracks = proposal.scope.tracks;
    std::sort(c.scopeTracks.begin(), c.scopeTracks.end());
    c.begin = proposal.scope.begin;
    c.end = proposal.scope.end;
    std::sort(readTracks.begin(), readTracks.end());
    readTracks.erase(std::unique(readTracks.begin(), readTracks.end()), readTracks.end());
    c.readTracks = std::move(readTracks);
    c.earlyNotes = proposal.earlyNotes;
    return c;
}

std::vector<ContextFinding> contextFindings(const Composition& base, const Composition& head, const ProposalContext& ctx) {
    std::vector<ContextFinding> out;
    const int first = barOf(head, ctx.begin);
    const int last = lastBarOf(head, ctx);
    auto add = [&](ContextKind k, std::vector<int> bars, std::vector<StableId> tracks = {}) {
        if (bars.empty()) return;
        ContextFinding f;
        f.kind = k;
        f.bars = std::move(bars);
        f.tracks = std::move(tracks);
        out.push_back(std::move(f));
    };
    std::vector<int> bars;
    for (int b = first; b <= last; ++b)
        if (chordsInBar(base, b) != chordsInBar(head, b)) bars.push_back(b + 1);
    add(ContextKind::Chords, bars);

    bars.clear();
    for (int b = 0; b <= last; ++b)
        if (!(keyAtBar(base, b) == keyAtBar(head, b))) bars.push_back(b + 1);
    add(ContextKind::Key, bars);

    bars.clear();
    for (int b = 0; b <= last; ++b)
        if (timeAtBar(base, b) != timeAtBar(head, b)) bars.push_back(b + 1);
    add(ContextKind::Meter, bars);

    bars.clear();
    {
        const auto a = boundaries(base), h = boundaries(head);
        std::set<int> diff;
        std::set_symmetric_difference(a.begin(), a.end(), h.begin(), h.end(), std::inserter(diff, diff.end()));
        for (int b : diff)
            if (b >= 0 && b <= last) bars.push_back(b + 1);
    }
    {  // MG-4967: after a swap of sections of equal length every border is as before
        std::set<int> written;
        for (int b = first; b <= last; ++b) written.insert(b);
        const auto moved = movedSections(base, head, written);
        const bool onlyMoved = bars.empty();
        if (onlyMoved)
            for (const MovedSection& m : moved)
                for (int b = m.firstBar; b <= m.lastBar; ++b) bars.push_back(b);
        add(ContextKind::Form, bars);
        if (!moved.empty()) {
            out.back().onlyMoved = onlyMoved;
            for (const MovedSection& m : moved) out.back().moved.push_back(describeMovedSection(m));
        }
    }

    auto trackFindings = [&](ContextKind k, const std::vector<StableId>& tracks) {
        for (StableId id : tracks) {
            std::vector<int> tb;
            for (int b = first; b <= last; ++b)
                if (notesInBar(base, id, b, ctx) != notesInBar(head, id, b, ctx))
                    tb.push_back(b + 1);
            add(k, tb, {id});
        }
    };
    trackFindings(ContextKind::Scope, ctx.scopeTracks);
    std::vector<StableId> others;
    for (StableId id : ctx.readTracks)
        if (!std::binary_search(ctx.scopeTracks.begin(), ctx.scopeTracks.end(), id)) others.push_back(id);
    trackFindings(ContextKind::Track, others);
    // Emission order is already kind order; within a kind, tracks ascend.
    return out;
}

std::string describeFindings(const std::vector<ContextFinding>& findings) {
    std::string out;
    for (const auto& f : findings) {
        if (!out.empty()) out += "; ";
        std::string moved;
        for (const std::string& m : f.moved) moved += (moved.empty() ? "" : "; ") + m;
        if (f.onlyMoved) {
            out += moved;
            continue;
        }
        out += contextKindName(f.kind);
        for (StableId t : f.tracks) out += " T" + std::to_string(t);
        out += " bars ";
        for (std::size_t i = 0; i < f.bars.size();) {
            std::size_t j = i;
            while (j + 1 < f.bars.size() && f.bars[j + 1] == f.bars[j] + 1) ++j;
            if (i) out += ", ";
            out += std::to_string(f.bars[i]);
            if (j > i) out += "-" + std::to_string(f.bars[j]);
            i = j + 1;
        }
        if (!moved.empty()) out += "; " + moved;
    }
    return out;
}

Result<std::vector<ContextFinding>> checkProposalContext(WorkspaceService& service, const ProposalContext& context,
                                                         std::string_view branch) {
    using R = Result<std::vector<ContextFinding>>;
    auto head = service.snapshot(branch);
    if (!head) return head.error();
    auto base = service.snapshotAt(context.baseRevision.str());
    if (!base) return R::fail("ws.proposal.base", "the proposal's base revision cannot be read: " + base.error().message);
    if (base.value().token.str() != context.baseToken)
        return R::fail("ws.proposal.base", "the proposal's base token does not name its base revision");
    if (head.value().token.str() == context.baseToken) return std::vector<ContextFinding>{};
    return contextFindings(base.value().envelope.score, head.value().envelope.score, context);
}

Result<CommitResult> acceptWithContext(WorkspaceService& service, const edit::ScopedProposal& proposal,
                                       const ProposalContext& context, std::string_view branch, const Actor& caller) {
    using R = Result<CommitResult>;
    if (proposal.baseToken != context.baseToken)
        return R::fail("ws.proposal.base", "the context was not recorded for this proposal's base");
    auto findings = checkProposalContext(service, context, branch);
    if (!findings) return findings.error();
    if (!findings.value().empty())
        return R::fail("ws.proposal.context_stale", "context changed since " + context.baseRevision.str() + ": " +
                                                        describeFindings(findings.value()) +
                                                        "; nothing was changed, regenerate on the current version");
    return acceptScopedProposal(service, proposal, branch, caller);
}

Result<Composition> placeOnHead(const Composition& head, const edit::ScopedProposal& proposal) {
    using R = Result<Composition>;
    const auto& sc = proposal.scope;
    Composition out = head;
    std::set<StableId> used;
    StableId maxId = 0;
    for (const auto& t : out.tracks) {
        used.insert(t.id);
        maxId = std::max(maxId, t.id);
        for (const auto& n : t.notes) {
            used.insert(n.id);
            maxId = std::max(maxId, n.id);
        }
    }
    const OwnedBars bars = ownedBars(head, sc.begin, sc.end, proposal.earlyNotes);  // MG-5404
    auto inRange = [&](const Note& n) { return bars.contains(n); };
    // Ids freed by removing the head's in-range notes may be reused by the proposal's notes.
    for (StableId id : sc.tracks) {
        Track* t = out.findTrack(id);
        if (!t) return R::fail("ws.proposal.context_stale", "scope track T" + std::to_string(id) + " is not on the head");
        for (const auto& n : t->notes)
            if (inRange(n)) used.erase(n.id);
        t->notes.erase(std::remove_if(t->notes.begin(), t->notes.end(), inRange), t->notes.end());
    }
    if (out.nextId <= maxId) out.nextId = maxId + 1;
    for (StableId id : sc.tracks) {
        const Track* src = nullptr;
        for (const auto& t : proposal.result.tracks)
            if (t.id == id) src = &t;
        Track* dst = out.findTrack(id);
        if (!src || !dst) continue;
        for (Note n : src->notes) {
            if (!inRange(n)) continue;
            if (n.id == 0 || used.count(n.id)) n.id = out.allocateId();
            used.insert(n.id);
            if (out.nextId <= n.id) out.nextId = n.id + 1;
            dst->notes.push_back(n);
        }
        dst->sortEvents();
    }
    return out;
}

Result<DisjointAccept> acceptIfDisjoint(WorkspaceService& service, const edit::ScopedProposal& proposal,
                                        const ProposalContext& context, std::string_view branch, const Actor& caller) {
    using R = Result<DisjointAccept>;
    if (proposal.baseToken != context.baseToken)
        return R::fail("ws.proposal.base", "the context was not recorded for this proposal's base");
    auto head = service.snapshot(branch);
    if (!head) return head.error();
    DisjointAccept out;
    out.check.baseRevision = context.baseRevision.str();
    out.check.headRevision = head->revision.id.str();
    if (head->token.str() == context.baseToken) {
        auto res = acceptScopedProposal(service, proposal, branch, caller);
        if (!res) return res.error();
        out.commit = res.value();
        return out;
    }
    auto findings = checkProposalContext(service, context, branch);
    if (!findings) return findings.error();
    if (!findings->empty())
        return R::fail("ws.proposal.context_stale", "context changed since " + context.baseRevision.str() + ": " +
                                                        describeFindings(findings.value()) + "; nothing was changed");
    auto placed = placeOnHead(head->envelope.score, proposal);
    if (!placed) return placed.error();

    StagedMerge staged;
    staged.current = head->envelope;
    staged.proposed = head->envelope;
    staged.proposed.score = placed.value();
    const auto added = semanticFindings(staged);
    if (!added.empty()) {
        std::string msg = "placing the proposal on " + out.check.headRevision + " adds ";
        for (std::size_t i = 0; i < added.size(); ++i) {
            if (i) msg += "; ";
            msg += added[i].kind + " bar " + std::to_string(added[i].bar) + " tracks ";
            for (std::size_t k = 0; k < added[i].trackNames.size(); ++k)
                msg += (k ? "+" : "") + added[i].trackNames[k];
        }
        return R::fail("ws.proposal.semantic", msg + "; nothing was changed");
    }
    std::string reason = "scoped regeneration placed from " + out.check.baseRevision + " onto " + out.check.headRevision;
    auto req = scopedChangeRequest(proposal, std::string(branch), head->envelope, std::move(reason));
    if (!req) return req.error();
    req.value().baseToken = head->token.str();
    req.value().proposed.score = placed.value();
    req.value().proposed.locks = orch::lockSummaryOf(req.value().proposed.score);
    auto res = service.commit(req.value(), caller);
    if (!res) return res.error();
    out.commit = res.value();
    out.placed = true;
    out.check.status = "passed";
    out.check.findings = 0;
    return out;
}

Json semanticCheckJson(const SemanticCheck& c) {
    return Json(JsonObject{{"status", Json(c.status)},
                           {"findings", Json(static_cast<std::int64_t>(c.findings))},
                           {"rules", Json(c.rules)},
                           {"base_revision", Json(c.baseRevision)},
                           {"head_revision", Json(c.headRevision)}});
}

}  // namespace mg::ws
