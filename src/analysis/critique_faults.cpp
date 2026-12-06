// MG-748 (R6-161): critique fault classes. See include/midigenesis/analysis/critique_faults.h and
// specs/748-mg-748-counterfactual-planted-fault-critique-harness/plan.md D1-D2. Target tracks follow R6-018/MG-681
// (top voice: first pitched Lead track, else the highest mean pitch; bass: first pitched Bass track, else the lowest mean
// pitch of two or more pitched tracks). Integer arithmetic and the portable RandomStream only.
#include "midigenesis/analysis/critique_faults.h"

#include <algorithm>

#include "midigenesis/analysis/transform_suite.h"
#include "midigenesis/core/random.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {

namespace {

int pc(int p) { return ((p % 12) + 12) % 12; }

bool pitched(const Track& t) {
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel && !t.notes.empty();
}

double meanPitch(const Track& t) {
    std::int64_t sum = 0;
    for (const auto& n : t.notes) sum += n.pitch;
    return t.notes.empty() ? 0.0 : static_cast<double>(sum) / static_cast<double>(t.notes.size());
}

int topVoice(const Composition& c) {
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (pitched(c.tracks[i]) && c.tracks[i].role == TrackRole::Lead) return static_cast<int>(i);
    int best = -1;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (pitched(c.tracks[i]) && (best < 0 || meanPitch(c.tracks[i]) > meanPitch(c.tracks[static_cast<std::size_t>(best)]))) best = static_cast<int>(i);
    return best;
}

int bassTrack(const Composition& c) {
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (pitched(c.tracks[i]) && c.tracks[i].role == TrackRole::Bass) return static_cast<int>(i);
    int best = -1, count = 0;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        if (!pitched(c.tracks[i])) continue;
        ++count;
        if (best < 0 || meanPitch(c.tracks[i]) < meanPitch(c.tracks[static_cast<std::size_t>(best)])) best = static_cast<int>(i);
    }
    return count >= 2 ? best : -1;
}

const ChordEvent* chordAt(const Composition& c, Tick t) {
    for (const auto& ch : c.chords)
        if (ch.start <= t && t < ch.start + ch.duration) return &ch;
    return nullptr;
}

bool inChord(const ChordEvent* ch, int pitch) {
    return ch && std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), pc(pitch)) != ch->pitchClasses.end();
}

std::string sectionAt(const Composition& c, int bar0) {
    for (const auto& s : c.sections)
        if (bar0 >= s.startBar && bar0 < s.startBar + s.bars) return s.label;
    return {};
}

struct Edit {
    std::size_t note = 0;  // index into the target track's notes
    std::string field;     // pitch | velocity | duration
    int from = 0, to = 0;
};

using Fail = Result<CritiqueFaultResult>;

// The edits of class `cls` on track `ti` for the window [a, e). Locked notes (or a locked track) are never edited.
std::vector<Edit> editsFor(const Composition& c, const std::string& cls, std::size_t ti, Tick a, Tick e, int bassIndex,
                           const std::vector<int>& scale) {
    std::vector<Edit> out;
    const Track& t = c.tracks[ti];
    if (t.locked) return out;
    std::vector<std::size_t> idx;
    for (std::size_t k = 0; k < t.notes.size(); ++k)
        if (!t.notes[k].locked && t.notes[k].start >= a && t.notes[k].start < e) idx.push_back(k);
    std::stable_sort(idx.begin(), idx.end(), [&](std::size_t x, std::size_t y) {
        const Note& p = t.notes[x];
        const Note& q = t.notes[y];
        if (p.start != q.start) return p.start < q.start;
        if (p.pitch != q.pitch) return p.pitch > q.pitch;
        return p.id < q.id;
    });
    if (cls == "register_collision") {
        int high = -1;
        for (const auto& n : c.tracks[static_cast<std::size_t>(bassIndex)].notes)
            if (n.start < e && n.end() > a) high = std::max(high, n.pitch);
        if (high < 0) return out;
        for (auto k : idx) {
            const int p = t.notes[k].pitch;
            if (p <= high) continue;
            const int to = p - 12 * ((p - high + 11) / 12);
            if (to >= 0) out.push_back({k, "pitch", p, to});
        }
    } else if (cls == "off_key_notes") {
        auto in = [&](int x) { return std::find(scale.begin(), scale.end(), pc(x)) != scale.end(); };
        for (auto k : idx) {
            const int p = t.notes[k].pitch;
            if (!in(p)) continue;
            int to = -1;
            if (!in(p + 1) && p + 1 <= 127) to = p + 1;
            else if (!in(p - 1) && p - 1 >= 0) to = p - 1;
            if (to >= 0) out.push_back({k, "pitch", p, to});
        }
    } else if (cls == "leap_insertion") {
        int onset = 0;
        Tick last = -1;
        for (auto k : idx) {
            const Note& n = t.notes[k];
            if (n.start == last) continue;  // the line: the highest note at each onset
            last = n.start;
            if (onset++ % 2 == 0) continue;
            const int to = n.pitch + 12 <= 127 ? n.pitch + 12 : n.pitch - 12;
            out.push_back({k, "pitch", n.pitch, to});
        }
    } else if (cls == "density_spike") {
        for (auto k : idx)
            if (t.notes[k].duration >= 2) out.push_back({k, "duration", static_cast<int>(t.notes[k].duration), static_cast<int>(t.notes[k].duration / 2)});
    } else if (cls == "flattened_velocity") {
        for (auto k : idx)
            if (t.notes[k].velocity != 64) out.push_back({k, "velocity", t.notes[k].velocity, 64});
    } else if (cls == "bass_non_chord_tones") {
        for (auto k : idx) {
            const Note& n = t.notes[k];
            const ChordEvent* ch = chordAt(c, n.start);
            if (!ch || !inChord(ch, n.pitch)) continue;
            int to = -1;
            if (!inChord(ch, n.pitch + 1) && n.pitch + 1 <= 127) to = n.pitch + 1;
            else if (!inChord(ch, n.pitch - 1) && n.pitch - 1 >= 0) to = n.pitch - 1;
            if (to >= 0) out.push_back({k, "pitch", n.pitch, to});
        }
    }
    return out;
}

}  // namespace

const std::vector<std::string>& critiqueFaultClasses() {
    static const std::vector<std::string> v = {"register_collision", "off_key_notes", "leap_insertion",
                                               "density_spike", "flattened_velocity", "bass_non_chord_tones"};
    return v;
}

const std::vector<int>& critiqueFaultSizes() {
    static const std::vector<int> v = {2, 8};
    return v;
}

int critiqueSongBars(const Composition& c) {
    int bars = 0;
    for (const auto& s : c.sections) bars = std::max(bars, s.startBar + s.bars);
    Tick end = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) end = std::max(end, n.end());
    if (end > 0) bars = std::max(bars, c.timeMap.tickToBar(end - 1).bar + 1);
    return bars;
}

Result<CritiqueFaultResult> plantCritiqueFault(const Composition& in, const CritiqueFaultRequest& r) {
    const auto& classes = critiqueFaultClasses();
    if (std::find(classes.begin(), classes.end(), r.faultClass) == classes.end())
        return Fail::fail("critique_fault.unknown_class", "unknown critique fault class '" + r.faultClass + "'");
    const auto& sizes = critiqueFaultSizes();
    if (std::find(sizes.begin(), sizes.end(), r.size) == sizes.end())
        return Fail::fail("critique_fault.unknown_size", "critique fault sizes are 2 and 8 bars");
    const int bars = critiqueSongBars(in);
    if (bars < r.size) return Fail::fail("critique_fault.too_short", "the song is shorter than the fault size");

    const bool bassClass = r.faultClass == "bass_non_chord_tones";
    const int bi = bassTrack(in);
    if ((bassClass || r.faultClass == "register_collision") && bi < 0) return Fail::fail("critique_fault.no_bass", "no bass track");
    if (bassClass && in.chords.empty()) return Fail::fail("critique_fault.no_chords", "the song has no chords");
    const int ti = bassClass ? bi : topVoice(in);
    if (ti < 0 || (r.faultClass == "register_collision" && ti == bi)) return Fail::fail("critique_fault.no_track", "no pitched target track");

    std::vector<int> scale;
    if (r.faultClass == "off_key_notes") {
        auto s = theory::findScale(in.key.scale);
        if (!s.ok()) s = theory::findScale("major");
        if (s.ok()) scale = theory::scalePitchClasses(in.key.tonic, s.value());
    }

    struct Cand {
        int bar0;
        std::vector<Edit> edits;
    };
    std::vector<Cand> cands;
    const auto track = static_cast<std::size_t>(ti);
    for (int b = 0; b + r.size <= bars; ++b) {
        auto ed = editsFor(in, r.faultClass, track, in.timeMap.barToTick(b), in.timeMap.barToTick(b + r.size), bi, scale);
        if (ed.size() >= 2) cands.push_back({b, std::move(ed)});
    }
    if (cands.empty()) return Fail::fail("critique_fault.no_eligible_window", "no window with at least two editable notes");
    RandomStream rng = RandomStream(r.seed).substream("critique_fault." + r.faultClass + "." + std::to_string(r.size));
    const Cand& pick = cands[static_cast<std::size_t>(rng.below(cands.size()))];

    Composition out = in;
    Track& ot = out.tracks[track];
    Json edits = Json::array();
    std::vector<Note> added;
    for (const auto& e : pick.edits) {
        Note& n = ot.notes[e.note];
        Json j = Json::object();
        j["id"] = static_cast<std::int64_t>(n.id);
        j["field"] = e.field;
        j["from"] = e.from;
        j["to"] = e.to;
        edits.push(j);
        if (e.field == "pitch") n.pitch = e.to;
        else if (e.field == "velocity") n.velocity = e.to;
        else if (e.field == "duration") {
            Note second = n;
            second.id = out.allocateId();
            second.start = n.start + e.to;
            second.duration = n.duration - e.to;
            n.duration = e.to;
            added.push_back(second);
            Json a = Json::object();
            a["id"] = static_cast<std::int64_t>(second.id);
            a["field"] = "added";
            a["from"] = Json();
            a["to"] = second.pitch;
            a["start"] = static_cast<std::int64_t>(second.start);
            a["duration"] = static_cast<std::int64_t>(second.duration);
            edits.push(a);
        }
    }
    for (auto& n : added) ot.notes.push_back(n);
    ot.sortEvents();

    Json L = Json::object();
    L["schema"] = kCritiqueFaultLabelsSchema;
    L["version"] = kCritiqueFaultListVersion;
    L["song"] = r.songId;
    L["class"] = r.faultClass;
    L["size"] = r.size;
    L["seed"] = static_cast<std::int64_t>(r.seed);
    L["track"] = in.tracks[track].name;
    L["track_index"] = ti;
    L["track_id"] = static_cast<std::int64_t>(in.tracks[track].id);
    L["bar"] = pick.bar0 + 1;
    L["bar_last"] = pick.bar0 + r.size;
    L["section"] = sectionAt(in, pick.bar0);
    L["edits"] = edits;
    L["input_sha256"] = compositionSha256(in);
    L["output_sha256"] = compositionSha256(out);
    return CritiqueFaultResult{std::move(out), std::move(L)};
}

}  // namespace mg::analysis
