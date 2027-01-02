#include "midigenesis/workspace/stale_parts.h"

#include <algorithm>
#include <set>
#include <tuple>

#include "midigenesis/core/text.h"
#include "midigenesis/workspace/answer_source.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/stale_edit.h"

namespace mg::ws {

namespace {

using Sound = std::tuple<Tick, int, Tick>;  // start, pitch, length
std::vector<Sound> soundsIn(const Track* t, Tick from, Tick to) {
    std::vector<Sound> out;
    if (t)
        for (const Note& n : t->notes)
            if (n.start < to && n.end() > from) out.emplace_back(n.start, n.pitch, n.duration);
    std::sort(out.begin(), out.end());
    return out;
}

const Track* trackOf(const Composition& c, StableId id) {
    for (const Track& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

// The chords in [from, to) by the notes they contain, their bass and their place. "Bb" and "A#" are the same.
using Chord = std::tuple<Tick, Tick, std::vector<int>, int>;
std::vector<Chord> chordsIn(const Composition& c, Tick from, Tick to) {
    std::vector<Chord> out;
    for (const ChordEvent& e : c.chords) {
        if (e.start >= to || e.start + e.duration <= from) continue;
        std::vector<int> notes = e.pitchClasses;
        std::sort(notes.begin(), notes.end());
        out.emplace_back(e.start, e.duration, std::move(notes), e.bass < 0 ? e.root : e.bass);
    }
    std::sort(out.begin(), out.end());
    return out;
}

KeySignature keyAt(const Composition& c, int bar) {
    KeySignature key = c.key;
    int from = -1;
    for (const KeyChange& k : c.keyChanges)
        if (k.bar <= bar && k.bar >= from) {
            key = k.key;
            from = k.bar;
        }
    return key;
}

bool sameMetre(const Composition& a, const Composition& b, int bar) {
    const MeterChange x = a.timeMap.meterAtBar(bar), y = b.timeMap.meterAtBar(bar);
    return x.numerator == y.numerator && x.denominator == y.denominator && a.timeMap.barToTick(bar) == b.timeMap.barToTick(bar);
}

}  // namespace

ProposalCheck checkProposal(WorkspaceService& service, std::string_view candidate, std::string_view candidateHash) {
    ProposalCheck out;
    const auto unknown = [&out](const Error& e) {
        out.state = "unknown";
        out.code = e.code;
        out.detail = e.message;
        return out;
    };
    // The steps of the acceptance with the merge option (studio_proposals.cpp), in the same order.
    const auto staged = stagePromotion(service, "main", candidate, candidateHash, {}, {.checkSinceDraft = false});
    if (!staged.ok()) return unknown(staged.error());
    const StagedMerge& m = staged->merge;
    out.proposalBase = m.baseRevision.str();
    out.head = m.currentRevision.str();
    if (std::string changed = changedAnswerSource(service, candidate, m.current.score); !changed.empty()) {  // MG-4968
        out.state = "stale";
        out.code = "ws.proposal.context_stale";
        out.detail = std::move(changed);
        return out;
    }
    if (!m.clean()) {
        const auto locked = std::count_if(m.conflicts.begin(), m.conflicts.end(), [](const MergeConflict& c) { return c.reason == "locked"; });
        out.state = locked > 0 ? "locked" : "conflict";
        out.code = locked > 0 ? "ws.merge.locked" : "ws.merge.conflicts";
        out.detail = locked > 0 ? "it changes " + std::to_string(locked) + " locked item(s)"
                                : "the song and the proposal both changed " + std::to_string(m.conflicts.size()) + " item(s)";
        return out;
    }
    if (m.baseRevision == m.currentRevision) {
        out.state = "current";
        return out;
    }
    const auto from = service.snapshotAt(m.baseRevision.str());
    if (!from.ok()) return unknown(from.error());
    const auto made = service.snapshotAt(candidate);
    if (!made.ok()) return unknown(made.error());
    if (const auto s = checkStaleCandidate(from->envelope.score, made->envelope.score, m.current.score, m.proposed.score); !s.ok()) {
        out.state = s.error().code == "ws.merge.conflicts" ? "conflict" : "stale";  // MG-4156: a tempo both versions changed
        out.code = s.error().code;
        out.detail = s.error().message;
        return out;
    }
    out.state = "fits";
    return out;
}

namespace {

std::vector<StalePart> findStaleParts(const StagedMerge& merge, bool sinceDraft) {
    const Composition& merged = merge.proposed.score;
    const Composition& song = merge.current.score;
    const Composition& draft = merge.incoming.score;
    const Composition& common = merge.base.score;
    const int bars = merged.totalBars();
    std::vector<StalePart> out;
    for (const Track& part : merged.tracks) {
        // They follow no chord and no key. The channel counts only for a promotion's notice: merge reports stay as they are (MG-4737 FR-008).
        const bool drums = part.role == TrackRole::Drums || part.role == TrackRole::Percussion || (sinceDraft && part.channel == kPercussionChannel);
        for (const bool fromDraft : {false, true}) {
            if (sinceDraft && !fromDraft) continue;
            const Composition& source = fromDraft ? draft : song;
            std::set<int> stale;
            std::set<std::string> kinds;
            for (int bar = 0; bar < bars; ++bar) {
                const Tick from = merged.timeMap.barToTick(bar), to = merged.timeMap.barToTick(bar + 1);
                const auto now = soundsIn(&part, from, to);
                if (now.empty() || (now != soundsIn(trackOf(song, part.id), from, to)) != fromDraft) continue;
                const auto differs = [&](const char* kind) {
                    stale.insert(bar + 1);
                    kinds.insert(kind);
                };
                if (!sameMetre(source, merged, bar) && (!sinceDraft || !sameMetre(common, song, bar))) differs("metre");
                if (drums) continue;
                if (chordsIn(source, from, to) != chordsIn(merged, from, to) &&
                    (!sinceDraft || chordsIn(common, from, to) != chordsIn(song, from, to)))
                    differs("chords");
                if (!(keyAt(source, bar) == keyAt(merged, bar)) && (!sinceDraft || !(keyAt(common, bar) == keyAt(song, bar)))) differs("key");
            }
            if (!stale.empty())
                out.push_back({part.id, part.name, fromDraft ? "draft" : "song", {kinds.begin(), kinds.end()}, {stale.begin(), stale.end()}});
        }
    }
    return out;
}

}  // namespace

std::vector<StalePart> staleParts(const StagedMerge& merge) { return findStaleParts(merge, false); }
std::vector<StalePart> stalePartsSinceDraft(const StagedMerge& merge) { return findStaleParts(merge, true); }

Json stalePartsJson(const std::vector<StalePart>& parts) {
    Json out = Json::array();
    for (const StalePart& p : parts) {
        Json j = Json::object();
        j["track"] = Json(static_cast<std::int64_t>(p.track));
        j["track_name"] = Json(p.trackName);
        j["from"] = Json(p.from);
        Json kinds = Json::array(), bars = Json::array();
        for (const std::string& k : p.kinds) kinds.push(Json(k));
        for (int b : p.bars) bars.push(Json(b));
        j["kinds"] = kinds;
        j["bars"] = bars;
        out.push(j);
    }
    return out;
}

std::string describeStaleParts(const std::vector<StalePart>& parts) {
    std::string out;
    for (const StalePart& p : parts) {
        std::string bars;
        for (std::size_t i = 0; i < p.bars.size(); ++i) {
            std::size_t last = i;
            while (last + 1 < p.bars.size() && p.bars[last + 1] == p.bars[last] + 1) ++last;
            bars += (bars.empty() ? "" : ", ") + std::to_string(p.bars[i]) + (last > i ? "-" + std::to_string(p.bars[last]) : "");
            i = last;
        }
        std::string kinds;
        for (const std::string& k : p.kinds) kinds += (kinds.empty() ? "" : ", ") + k;
        out += (out.empty() ? "" : "; ") + text::oneLine(p.trackName) + (p.bars.size() > 1 ? ", bars " : ", bar ") + bars + " (" + kinds + ")";
    }
    return out;
}

}  // namespace mg::ws
