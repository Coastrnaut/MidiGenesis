// See analysis/harmony_notes.h (MG-3320).
#include "midigenesis/analysis/harmony_notes.h"

#include <algorithm>
#include <cstdint>
#include <tuple>

#include "midigenesis/analysis/import_estimate.h"

namespace mg::analysis {
namespace {

bool isDrums(const Track& t) { return t.role == TrackRole::Drums || t.channel == kPercussionChannel; }

std::vector<int> pcsOf(const ChordEvent& c) {
    std::vector<int> v;
    for (int p : c.pitchClasses) v.push_back(((p % 12) + 12) % 12);
    std::stable_sort(v.begin(), v.end());  // ints: the order is total either way (unspecified-order guard)
    v.erase(std::unique(v.begin(), v.end()), v.end());
    return v;
}

std::optional<ChordEvent> declaredAt(const Composition& song, Tick t) {
    std::optional<ChordEvent> found;
    for (const ChordEvent& c : song.chords)
        if (c.start <= t && t < c.start + c.duration && (!found || c.start >= found->start)) found = c;
    return found;
}

Json chordJson(const std::optional<ChordEvent>& c) {
    if (!c) return Json();
    Json j = Json::object();
    j["symbol"] = c->symbol;
    j["root"] = c->root;
    Json pcs = Json::array();
    for (int p : pcsOf(*c)) pcs.push(p);
    j["pitch_classes"] = pcs;
    return j;
}

}  // namespace

Result<HarmonyMap> harmonyFromNotes(const Composition& song) {
    using R = Result<HarmonyMap>;
    HarmonyMap m;
    Tick end = 0;
    for (const Track& t : song.tracks)
        for (const Note& n : t.notes) end = std::max(end, n.end());
    if (end <= 0) return m;
    const BarPosition last = song.timeMap.tickToBar(end);
    const int bars = last.bar + (last.tickInBar > 0 ? 1 : 0);
    if (bars > kEstimateMaxBars)
        return R::fail("theory.harmony_notes.too_long",
                       "the song has " + std::to_string(bars) + " bars; the map is made for at most " + std::to_string(kEstimateMaxBars));
    for (int b = 0; b < bars; ++b) {
        BarHarmony row;
        row.bar = b + 1;
        row.start = song.timeMap.barToTick(b);
        const SoundingChord s = soundingChord(song, row.start, song.timeMap.barToTick(b + 1));
        row.heard = s.chord;
        row.sounding = s.sounding;
        row.declared = declaredAt(song, row.start);
        if (!row.heard || !row.declared) row.agreement = "unknown";
        else if (row.heard->root == row.declared->root && pcsOf(*row.heard) == pcsOf(*row.declared)) row.agreement = "agree";
        else row.agreement = "differ";
        if (row.heard) ++m.heard;
        if (row.agreement == "agree") ++m.agree;
        else if (row.agreement == "differ") ++m.differ;
        else ++m.unknown;
        m.bars.push_back(std::move(row));
    }
    for (std::size_t ti = 0; ti < song.tracks.size(); ++ti) {
        const Track& t = song.tracks[ti];
        if (isDrums(t)) continue;
        for (const Note& n : t.notes) {
            const BarPosition at = song.timeMap.tickToBar(n.start);
            if (at.bar < 0 || at.bar >= bars) continue;
            const BarHarmony& row = m.bars[static_cast<std::size_t>(at.bar)];
            if (!row.heard) continue;
            const std::vector<int> tones = pcsOf(*row.heard);
            if (std::binary_search(tones.begin(), tones.end(), n.pitch % 12)) continue;
            const Tick beatTicks = std::max<Tick>(1, song.timeMap.ticksPerBeat(at.bar));
            m.nonChordTones.push_back({t.name, static_cast<int>(ti), at.bar + 1, static_cast<int>(at.tickInBar / beatTicks) + 1,
                                       at.tickInBar % beatTicks, n.pitch, n.start});
        }
    }
    // stable_sort: tones that tie on start, track and pitch keep the order they were found in (unspecified-order guard)
    std::stable_sort(m.nonChordTones.begin(), m.nonChordTones.end(), [](const NonChordTone& a, const NonChordTone& b) {
        return std::tie(a.start, a.trackIndex, a.pitch) < std::tie(b.start, b.trackIndex, b.pitch);
    });
    return m;
}

Json harmonyMapJson(const HarmonyMap& m) {
    Json j = Json::object();
    j["schema"] = kHarmonyNotesSchema;
    Json bars = Json::array();
    for (const BarHarmony& r : m.bars) {
        Json b = Json::object();
        b["bar"] = r.bar;
        b["start"] = Json(static_cast<std::int64_t>(r.start));
        b["heard"] = chordJson(r.heard);
        Json s = Json::array();
        for (int p : r.sounding) s.push(p);
        b["sounding"] = s;
        b["declared"] = chordJson(r.declared);
        b["agreement"] = r.agreement;
        bars.push(b);
    }
    j["bars"] = bars;
    Json tones = Json::array();
    for (const NonChordTone& n : m.nonChordTones) {
        Json t = Json::object();
        t["track"] = n.track;
        t["track_index"] = n.trackIndex;
        t["bar"] = n.bar;
        t["beat"] = n.beat;
        t["offset"] = Json(static_cast<std::int64_t>(n.offset));
        t["pitch"] = n.pitch;
        t["start"] = Json(static_cast<std::int64_t>(n.start));
        tones.push(t);
    }
    j["non_chord_tones"] = tones;
    Json c = Json::object();
    c["bars"] = static_cast<int>(m.bars.size());
    c["heard"] = m.heard;
    c["agree"] = m.agree;
    c["differ"] = m.differ;
    c["unknown"] = m.unknown;
    c["non_chord_tones"] = static_cast<int>(m.nonChordTones.size());
    j["counts"] = c;
    return j;
}

std::string harmonyMapText(const HarmonyMap& m) {
    std::string s;
    for (const BarHarmony& r : m.bars)
        s += "bar " + std::to_string(r.bar) + ": heard " + (r.heard ? r.heard->symbol : std::string("none")) + " declared " +
             (r.declared ? r.declared->symbol : std::string("none")) + " " + r.agreement + "\n";
    for (const NonChordTone& n : m.nonChordTones)
        s += "non-chord tone: " + n.track + " bar " + std::to_string(n.bar) + " beat " + std::to_string(n.beat) + " +" +
             std::to_string(n.offset) + " pitch " + std::to_string(n.pitch) + "\n";
    return s;
}

}  // namespace mg::analysis
