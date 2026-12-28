// MG-3000: see include/midigenesis/analysis/song_context.h.
#include "midigenesis/analysis/song_context.h"

#include <algorithm>
#include <cmath>

#include "midigenesis/analysis/key_estimate.h"

namespace mg::analysis {

namespace {

std::string nameOf(const KeySignature& k) {
    static const char* const kNames[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    return std::string(kNames[((k.tonic % 12) + 12) % 12]) + " " + k.scale;
}

// The notes-only key of the notes starting inside the stretch (drums and percussion are left out by the estimate),
// as section_cadence.cpp's localKeyOf reads it; the reason when it cannot be told.
void readKey(const Composition& c, KeyStretch& s) {
    const Tick a = c.timeMap.barToTick(s.firstBar), b = c.timeMap.barToTick(s.firstBar + s.bars);
    Composition part = c;
    part.keyDeclared = false;
    part.keyChanges.clear();
    part.chords.clear();
    for (auto& t : part.tracks)
        t.notes.erase(std::remove_if(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start < a || n.start >= b; }), t.notes.end());
    KeyOptions o;
    o.mode = KeyMode::NotesOnly;
    const auto e = estimateKeyWith(part, o);
    if (!e.ok() || !e->defined) s.reason = e.ok() && e->reason == "flat_distribution" ? "no clear key" : "no notes";
    else if (e->tied) s.reason = "tied";
    else if (!e->key) s.reason = "no clear key";
    else s.key = nameOf(*e->key);
}

double round4(double v) { return std::round(v * 1e4) / 1e4; }

double share(int part, int whole) { return whole > 0 ? static_cast<double>(part) / whole : 0.0; }

}  // namespace

SongContext songContext(const Composition& song) {
    SongContext r;
    Tick lastEnd = 0;
    for (const auto& t : song.tracks)
        for (const auto& n : t.notes) lastEnd = std::max(lastEnd, n.end());
    if (lastEnd > 0) r.bars = song.timeMap.tickToBar(lastEnd - 1).bar + 1;  // a note ending on a bar line opens no bar
    for (const auto& s : song.sections) r.bars = std::max(r.bars, s.startBar + s.bars);

    // Roles: accents against each track's median, coverage by the bars where the role starts a note.
    std::vector<TrackRole> order;  // each role once, at its first track with notes
    for (const auto& t : song.tracks)
        if (!t.notes.empty() && std::find(order.begin(), order.end(), t.role) == order.end()) order.push_back(t.role);
    for (const TrackRole role : order) {
        RoleAccents ra;
        ra.role = roleName(role);
        std::vector<bool> covered(static_cast<std::size_t>(r.bars), false);
        for (const auto& t : song.tracks) {
            if (t.role != role || t.notes.empty()) continue;
            ra.tracks.push_back(t.name);
            std::vector<int> v;
            for (const auto& n : t.notes) v.push_back(n.velocity);
            std::sort(v.begin(), v.end());
            const std::size_t m = v.size() / 2;
            const double median = v.size() % 2 ? v[m] : (v[m - 1] + v[m]) / 2.0;
            for (const auto& n : t.notes) {
                ++ra.notes;
                if (n.velocity >= median + kAccentAboveMedian) ++ra.accented;
                const int bar = song.timeMap.tickToBar(n.start).bar;
                if (bar >= 0 && bar < r.bars) covered[static_cast<std::size_t>(bar)] = true;
            }
        }
        ra.barsCovered = static_cast<int>(std::count(covered.begin(), covered.end(), true));
        ra.accentedShare = share(ra.accented, ra.notes);
        ra.coverage = share(ra.barsCovered, r.bars);
        r.roles.push_back(ra);
    }

    // Key stretches: the sections with bars in stored order, bars in no section as unknown runs; or 8-bar stretches.
    std::vector<bool> inSection(static_cast<std::size_t>(r.bars), false), known(static_cast<std::size_t>(r.bars), false);
    if (!song.sections.empty()) {
        for (const auto& s : song.sections) {
            if (s.bars <= 0) continue;
            KeyStretch k{s.startBar, s.bars, s.label, std::nullopt, {}};
            readKey(song, k);
            for (int b = s.startBar; b < s.startBar + s.bars && b < r.bars; ++b) {
                if (b < 0) continue;
                if (inSection[static_cast<std::size_t>(b)]) continue;  // overlapping sections: the first one that holds the bar decides
                inSection[static_cast<std::size_t>(b)] = true;
                known[static_cast<std::size_t>(b)] = k.key.has_value();
            }
            r.keys.push_back(k);
        }
        for (int b = 0; b < r.bars;) {
            if (inSection[static_cast<std::size_t>(b)]) { ++b; continue; }
            int e = b;
            while (e < r.bars && !inSection[static_cast<std::size_t>(e)]) ++e;
            r.keys.push_back({b, e - b, {}, std::nullopt, "no section"});
            b = e;
        }
    } else {
        for (int b = 0, w = 1; b < r.bars; b += 8, ++w) {
            KeyStretch k{b, std::min(8, r.bars - b), "bars " + std::to_string(b + 1) + "-" + std::to_string(std::min(b + 8, r.bars)), std::nullopt, {}};
            readKey(song, k);
            for (int i = b; i < b + k.bars; ++i)
                if (k.key) known[static_cast<std::size_t>(i)] = true;
            r.keys.push_back(k);
        }
    }
    r.keyCoverage = share(static_cast<int>(std::count(known.begin(), known.end(), true)), r.bars);

    // Metre runs, each up to the next change; the last up to the song's end (0 bars when it starts after it).
    const auto& meters = song.timeMap.meters();
    int metreBars = 0;
    for (std::size_t i = 0; i < meters.size(); ++i) {
        const int end = i + 1 < meters.size() ? std::min(meters[i + 1].bar, r.bars) : r.bars;
        MetreRun m{meters[i].numerator, meters[i].denominator, meters[i].bar, std::max(0, end - meters[i].bar)};
        metreBars += m.bars;
        r.metres.push_back(m);
    }
    r.metreCoverage = share(metreBars, r.bars);
    return r;
}

Json songContextToJson(const SongContext& context) {
    Json j = Json::object();
    j["bars"] = Json(context.bars);
    j["convention"] = Json("An accent is a note at least 10 velocity above its track's median. Keys are read from the notes of each section "
                           "(or 8-bar stretch) alone, drums left out. Coverage counts bars from bar 1 to the end of the last note or section.");
    Json roles = Json::array();
    for (const auto& r : context.roles) {
        Json o = Json::object();
        o["role"] = Json(r.role);
        Json tracks = Json::array();
        for (const auto& t : r.tracks) tracks.push(Json(t));
        o["tracks"] = tracks;
        o["notes"] = Json(r.notes);
        o["accented"] = Json(r.accented);
        o["accentedShare"] = Json(round4(r.accentedShare));
        o["barsCovered"] = Json(r.barsCovered);
        o["coverage"] = Json(round4(r.coverage));
        roles.push(o);
    }
    j["roles"] = roles;
    Json keys = Json::array();
    for (const auto& k : context.keys) {
        Json o = Json::object();
        o["firstBar"] = Json(k.firstBar + 1);
        o["bars"] = Json(k.bars);
        o["label"] = Json(k.label);
        o["key"] = k.key ? Json(*k.key) : Json();
        if (!k.key) o["reason"] = Json(k.reason);
        keys.push(o);
    }
    j["keys"] = keys;
    j["keyCoverage"] = Json(round4(context.keyCoverage));
    Json metres = Json::array();
    for (const auto& m : context.metres) {
        Json o = Json::object();
        o["numerator"] = Json(m.numerator);
        o["denominator"] = Json(m.denominator);
        o["firstBar"] = Json(m.firstBar + 1);
        o["bars"] = Json(m.bars);
        metres.push(o);
    }
    j["metres"] = metres;
    j["metreCoverage"] = Json(round4(context.metreCoverage));
    return j;
}

}  // namespace mg::analysis
