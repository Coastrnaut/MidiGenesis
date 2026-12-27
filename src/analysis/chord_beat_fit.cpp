// MG-2592 chord-beat fit and section scale rows (see chord_beat_fit.h). Qt-free.
#include "midigenesis/analysis/chord_beat_fit.h"

#include <algorithm>
#include <cmath>

#include "metric_families.h"
#include "midigenesis/analysis/section_cadence.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {

namespace {

bool fitTrack(const Track& t) { return detail::isPitched(t) && t.channel != kPercussionChannel && !t.notes.empty(); }

std::vector<int> pcSet(const ChordEvent& e) {
    std::vector<int> v;
    for (int x : e.pitchClasses) v.push_back(theory::pc(x));
    std::sort(v.begin(), v.end());
    v.erase(std::unique(v.begin(), v.end()), v.end());
    return v;
}

bool chordTone(const ChordEvent& ch, const std::vector<int>& tensions, int pitch) {
    const int p = theory::pc(pitch);
    if (std::any_of(ch.pitchClasses.begin(), ch.pitchClasses.end(), [&](int x) { return theory::pc(x) == p; })) return true;
    return std::any_of(tensions.begin(), tensions.end(), [&](int t) { return theory::pc(ch.root + t) == p; });
}

double round6(double v) { return std::round(v * 1e6) / 1e6; }

}  // namespace

ChordBeatAndSectionScale chordBeatAndSectionScaleFit(const Composition& c, const HarmonicSettings& s) {
    ChordBeatAndSectionScale out;
    std::vector<const ChordEvent*> chords;
    for (const auto& ch : c.chords) chords.push_back(&ch);
    std::stable_sort(chords.begin(), chords.end(), [](const ChordEvent* a, const ChordEvent* b) { return a->start < b->start; });
    std::vector<const ChordEvent*> changes;  // the chord event that starts at each change
    for (std::size_t i = 1; i < chords.size(); ++i)
        if (chords[i]->root != chords[i - 1]->root || pcSet(*chords[i]) != pcSet(*chords[i - 1])) changes.push_back(chords[i]);

    const auto rep = sectionCadencesLocalKey(c);
    for (const auto& sc : rep.sections) {
        SectionScaleRow row;
        row.section = sc.label;
        row.firstBar = sc.firstBar + 1;
        row.lastBar = sc.lastBar + 1;
        row.key = sc.keyKnown ? sectionCadenceKeyName(sc.key) : "";
        row.keySource = sc.keySource;
        out.sections.push_back(std::move(row));
    }

    for (const auto& t : c.tracks) {
        if (!fitTrack(t)) continue;
        ChordBeatFit f;
        f.track = t.name;
        if (c.chords.empty()) {
            f.reason = kChordBeatNoChordMap;
        } else {
            int on = 0;
            for (const ChordEvent* ch : changes) {
                bool sounding = false, tone = false;
                for (const auto& n : t.notes)
                    if (n.start <= ch->start && ch->start < n.start + n.duration) {
                        sounding = true;
                        tone = tone || chordTone(*ch, s.tensions, n.pitch);
                    }
                if (!sounding) continue;
                ++f.changes;
                if (tone) ++on;
            }
            if (f.changes > 0) f.chordTones = double(on) / double(f.changes);
            else f.reason = kChordBeatNoNote;
        }
        out.tracks.push_back(std::move(f));

        for (std::size_t i = 0; i < rep.sections.size(); ++i) {
            const auto& sc = rep.sections[i];
            const Tick a = c.timeMap.barToTick(sc.firstBar), b = c.timeMap.barToTick(sc.lastBar + 1);
            const KeySignature key = sc.keyKnown ? sc.key : c.key;
            auto scale = theory::findScale(key.scale);
            const theory::Scale sca = scale ? scale.value() : theory::findScale("major").value();
            double total = 0, in = 0;
            for (const auto& n : t.notes)
                if (n.start >= a && n.start < b) {
                    total += double(n.duration);
                    if (theory::inScale(n.pitch, key.tonic, sca)) in += double(n.duration);
                }
            SectionScaleTrack st;
            st.track = t.name;
            if (total > 0) st.inScaleTime = in / total;
            out.sections[i].tracks.push_back(std::move(st));
        }
    }
    return out;
}

Json sectionScaleJson(const std::vector<SectionScaleRow>& rows) {
    Json arr = Json::array();
    for (const auto& r : rows) {
        Json o = Json::object();
        o["section"] = r.section;
        o["first_bar"] = r.firstBar;
        o["last_bar"] = r.lastBar;
        o["key"] = r.key;
        o["key_source"] = r.keySource;
        Json ts = Json::array();
        for (const auto& t : r.tracks) {
            Json x = Json::object();
            x["track"] = t.track;
            x["in_scale_time"] = t.inScaleTime ? Json(round6(*t.inScaleTime)) : Json();
            ts.push(x);
        }
        o["tracks"] = ts;
        arr.push(o);
    }
    return arr;
}

}  // namespace mg::analysis
