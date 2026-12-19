// MG-2039: duration-aware chord fit. See include/midigenesis/analysis/chord_fit_span.h.
#include "midigenesis/analysis/chord_fit_span.h"

#include <algorithm>

#include "metric_families.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {

namespace {

// The onset reading's chord at t (metric_song.cpp chordAt): stable start order, last chord with start <= t < end.
const ChordEvent* chordAtTick(const std::vector<const ChordEvent*>& chords, Tick t) {
    const ChordEvent* cur = nullptr;
    for (const ChordEvent* ch : chords) {
        if (ch->start > t) break;
        if (t < ch->start + ch->duration) cur = ch;
    }
    return cur;
}

// The onset reading's chord-tone rule (metric_song.cpp chordTone).
bool isChordTone(const ChordEvent& ch, const std::vector<int>& tensions, int pitch) {
    const int p = theory::pc(pitch);
    if (std::any_of(ch.pitchClasses.begin(), ch.pitchClasses.end(), [&](int x) { return theory::pc(x) == p; })) return true;
    return std::any_of(tensions.begin(), tensions.end(), [&](int t) { return theory::pc(ch.root + t) == p; });
}

}  // namespace

std::vector<SpanChordFit> spanChordFitByTrack(const Composition& c, const HarmonicSettings& s) {
    std::vector<const ChordEvent*> chords;
    for (const auto& ch : c.chords) chords.push_back(&ch);
    std::stable_sort(chords.begin(), chords.end(), [](const ChordEvent* a, const ChordEvent* b) { return a->start < b->start; });
    std::vector<SpanChordFit> out;
    for (const auto& t : c.tracks) {
        if (!detail::isPitched(t) || t.channel == kPercussionChannel || t.notes.empty()) continue;
        SpanChordFit r;
        r.track = t.name;
        r.role = roleName(t.role);
        r.notes = t.notes.size();
        for (const auto& n : t.notes) {
            if (n.duration <= 0) continue;
            const Tick a = n.start, b = n.start + n.duration;
            // Cut points: the note's ends and every chord start or end strictly inside the note; one chord holds
            // between consecutive cuts because no chord event begins or ends there.
            std::vector<Tick> cuts = {a, b};
            for (const ChordEvent* ch : chords) {
                for (const Tick x : {ch->start, ch->start + ch->duration})
                    if (x > a && x < b) cuts.push_back(x);
            }
            std::stable_sort(cuts.begin(), cuts.end());
            cuts.erase(std::unique(cuts.begin(), cuts.end()), cuts.end());
            for (std::size_t i = 0; i + 1 < cuts.size(); ++i) {
                const std::int64_t len = cuts[i + 1] - cuts[i];
                const ChordEvent* ch = chordAtTick(chords, cuts[i]);
                if (!ch) {
                    r.uncoveredTicks += len;
                    continue;
                }
                r.coveredTicks += len;
                if (isChordTone(*ch, s.tensions, n.pitch)) r.chordToneTicks += len;
            }
        }
        if (r.coveredTicks > 0) r.share = static_cast<double>(r.chordToneTicks) / static_cast<double>(r.coveredTicks);
        out.push_back(std::move(r));
    }
    return out;
}

}  // namespace mg::analysis
