// MG-2472: read-only critique loop review. See the header.
#include "midigenesis/orchestration/critique_loop_review.h"

#include <algorithm>
#include <map>
#include <set>

#include "midigenesis/theory/theory.h"
#include "midigenesis/workspace/content_hash.h"

namespace mg::orch {

namespace {
using R = Result<ReopenedRound>;

bool chordOverlapsBar(const Composition& s, int bar0) {
    const Tick a = s.timeMap.barToTick(bar0), b = s.timeMap.barToTick(bar0 + 1);
    for (const auto& c : s.chords)
        if (c.start < b && c.start + c.duration > a) return true;
    return false;
}

bool pitchedTrack(const Track& t) {
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != 9;
}
}  // namespace

std::vector<MissingContextItem> criticMissingContext(const Composition& score) {
    std::vector<MissingContextItem> out;
    auto check = [&](int lastBar1, const std::string& label) {
        if (lastBar1 >= 1 && !chordOverlapsBar(score, lastBar1 - 1)) out.push_back({"unmapped_cadence", lastBar1, label});
    };
    if (score.sections.empty()) {
        check(score.totalBars(), "");
    } else {
        for (const auto& sec : score.sections) check(sec.startBar + sec.bars, sec.label);
    }
    return out;
}

ConstraintResolution resolveIntentConstraints(const std::vector<IntentConstraint>& constraints) {
    ConstraintResolution r;
    std::vector<bool> keep(constraints.size(), true);
    std::map<ConstraintKind, std::size_t> current;
    for (std::size_t i = 0; i < constraints.size(); ++i) {
        const auto& c = constraints[i];
        if (c.kind == ConstraintKind::Other) continue;
        auto it = current.find(c.kind);
        if (it == current.end()) {
            current[c.kind] = i;
            continue;
        }
        const auto& prev = constraints[it->second];
        if (prev.hard) {
            r.conflicts.push_back({prev, c});  // the hard one stays the reference
        } else {
            keep[it->second] = false;
            r.superseded.push_back({prev, c.id});
            it->second = i;
        }
    }
    for (std::size_t i = 0; i < constraints.size(); ++i)
        if (keep[i]) r.chosen.push_back(constraints[i]);
    return r;
}

std::vector<RejectedRound> rejectedRoundHistory(const CritiqueLoopState& state) {
    std::vector<RejectedRound> out;
    for (const auto& rec : state.rounds)
        if (!rec.kept) out.push_back({rec.round, rec.findingId, rec.patchHash, rec.reason});
    return out;
}

Result<ReopenedRound> reopenRejectedRound(const CritiqueLoopState& state, int round, std::string_view patchBytes) {
    const CritiqueRoundRecord* rec = nullptr;
    for (const auto& r : state.rounds)
        if (r.round == round) rec = &r;
    if (!rec) return R::fail("orch.critique.review.round", "the loop has no round " + std::to_string(round));
    if (rec->kept) return R::fail("orch.critique.review.kept", "round " + std::to_string(round) + " was kept, not rejected");
    if (ws::contentHash(ws::BlobKind::Patch, patchBytes) != rec->patchHash)
        return R::fail("orch.critique.review.patch", "the bytes are not the stored patch of round " + std::to_string(round));
    auto loaded = mgl::loadRecordedTransactionJson(patchBytes);
    if (!loaded.ok()) return R::fail("orch.critique.review.patch", "the stored patch does not load as a transaction");
    return ReopenedRound{*loaded.transaction, rec->baseToken};
}

std::vector<RoundStatus> critiqueRoundStatuses(const CritiqueLoopState& state) {
    std::vector<RoundStatus> out;
    for (const auto& rec : state.rounds) out.push_back({rec.round, rec.kept ? "kept" : "unheard"});
    return out;
}

std::vector<FalseEdit> falseChromaticEdits(const Composition& before, const Composition& after,
                                           const std::vector<StableId>& intentional, const std::string& chromaticism) {
    std::vector<FalseEdit> out;
    auto scale = theory::findScale(before.key.scale);
    if (!scale.ok()) scale = theory::findScale("major");
    const std::set<StableId> ids(intentional.begin(), intentional.end());
    std::map<StableId, const Note*> afterNotes;
    for (const auto& t : after.tracks)
        for (const auto& n : t.notes) afterNotes[n.id] = &n;
    for (const auto& t : before.tracks) {
        if (!pitchedTrack(t)) continue;
        for (const auto& n : t.notes) {
            if (theory::inScale(n.pitch, before.key.tonic, scale.value())) continue;
            if (!ids.count(n.id) && chromaticism != "passing") continue;
            auto it = afterNotes.find(n.id);
            if (it == afterNotes.end()) {
                out.push_back({n.id, t.name, n.pitch, -1});
            } else if (it->second->pitch != n.pitch || it->second->start != n.start || it->second->duration != n.duration) {
                out.push_back({n.id, t.name, n.pitch, it->second->pitch});
            }
        }
    }
    return out;
}

}  // namespace mg::orch
