// See midi/smf_located.h (MG-3334).
#include "midigenesis/midi/smf_located.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/midi/smf.h"

namespace mg::midi {
namespace doc {
namespace {

std::string fromLatin1(const std::string& raw) {
    std::string out;
    for (unsigned char c : raw) {
        if (c < 0x80) {
            out.push_back(static_cast<char>(c));
        } else {
            out.push_back(static_cast<char>(0xC0 | (c >> 6)));
            out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
        }
    }
    return out;
}

}  // namespace

// Bar, beat (both from 1) and offset of `tick` in the metre map of `d` at its PPQ (public since MG-3335).
void placeTick(const Doc& d, std::int64_t tick, int& bar, int& beat, std::int64_t& offset) {
    const std::int64_t ppq = d.ppq > 0 ? d.ppq : 480;
    auto metres = metreMap(d);
    std::vector<std::array<std::int64_t, 3>> m;
    for (const auto& x : metres)
        if (x[1] > 0 && x[2] > 0) m.push_back(x);
    if (m.empty() || m.front()[0] > 0) m.insert(m.begin(), {0, 4, 4});
    std::int64_t barsBefore = 0;
    for (std::size_t i = 0; i < m.size(); ++i) {
        const std::int64_t beatTicks = std::max<std::int64_t>(1, ppq * 4 / m[i][2]);
        const std::int64_t barTicks = std::max<std::int64_t>(1, beatTicks * m[i][1]);
        const std::int64_t start = m[i][0];
        const bool last = i + 1 == m.size() || m[i + 1][0] > tick;
        if (last) {
            const std::int64_t in = std::max<std::int64_t>(0, tick - start);
            bar = static_cast<int>(barsBefore + in / barTicks + 1);
            beat = static_cast<int>((in % barTicks) / beatTicks + 1);
            offset = (in % barTicks) % beatTicks;
            return;
        }
        barsBefore += (m[i + 1][0] - start + barTicks - 1) / barTicks;  // a change inside a bar starts the next bar
    }
}

namespace {

struct Key {
    std::string track;
    std::int64_t channel, onset, pitch;
    bool operator<(const Key& o) const { return std::tie(track, channel, onset, pitch) < std::tie(o.track, o.channel, o.onset, o.pitch); }
};
struct Played {
    std::int64_t duration, velocity;
    bool exact;
    bool operator<(const Played& o) const { return std::tie(duration, velocity) < std::tie(o.duration, o.velocity); }
};

std::map<Key, std::vector<Played>> grouped(const Doc& d, std::int64_t num, std::int64_t den) {
    std::map<Key, std::vector<Played>> g;
    for (const Note& n : notes(d)) {
        const std::string name = n[0] >= 0 && n[0] < static_cast<std::int64_t>(d.tracks.size()) ? fromLatin1(d.tracks[static_cast<std::size_t>(n[0])].name) : std::string();
        const bool exact = (n[1] * num) % den == 0;
        g[{name, n[5], n[1] * num / den, n[2]}].push_back({n[3] * num / den, n[4], exact});
    }
    for (auto& [k, v] : g) std::stable_sort(v.begin(), v.end());  // equal notes keep their file order (unspecified-order guard)
    return g;
}

}  // namespace

std::vector<NoteEvent> noteEvents(const Doc& a, const Doc& b) {
    const auto ga = grouped(a, 1, 1);
    const auto gb = grouped(b, a.ppq > 0 ? a.ppq : 480, b.ppq > 0 ? b.ppq : 480);
    std::set<Key> keys;
    for (const auto& [k, v] : ga) keys.insert(k);
    for (const auto& [k, v] : gb) keys.insert(k);
    std::vector<NoteEvent> out;
    auto add = [&](const Key& k, const char* id, const Played* pa, const Played* pb) {
        NoteEvent e;
        e.id = id;
        e.track = k.track;
        e.channel = k.channel;
        e.pitch = k.pitch;
        e.tick = k.onset;
        e.exact = pb ? pb->exact : true;
        if (pa) e.a = NoteValues{pa->duration, pa->velocity};
        if (pb) e.b = NoteValues{pb->duration, pb->velocity};
        placeTick(a, k.onset, e.bar, e.beat, e.offset);
        out.push_back(std::move(e));
    };
    static const std::vector<Played> none;
    for (const Key& k : keys) {
        auto ia = ga.find(k);
        auto ib = gb.find(k);
        const auto& va = ia == ga.end() ? none : ia->second;
        const auto& vb = ib == gb.end() ? none : ib->second;
        std::vector<Played> ra, rb;  // the notes left after the exact matches
        std::set_difference(va.begin(), va.end(), vb.begin(), vb.end(), std::back_inserter(ra));
        std::set_difference(vb.begin(), vb.end(), va.begin(), va.end(), std::back_inserter(rb));
        const std::size_t pairs = std::min(ra.size(), rb.size());
        for (std::size_t i = 0; i < pairs; ++i)
            add(k, ra[i].duration != rb[i].duration ? "smf.diff.note_length" : "smf.diff.note_velocity", &ra[i], &rb[i]);
        for (std::size_t i = pairs; i < ra.size(); ++i) add(k, "smf.diff.note_lost", &ra[i], nullptr);
        for (std::size_t i = pairs; i < rb.size(); ++i) add(k, "smf.diff.note_added", nullptr, &rb[i]);
    }
    std::stable_sort(out.begin(), out.end(), [](const NoteEvent& x, const NoteEvent& y) {
        return std::tie(x.tick, x.track, x.pitch, x.id) < std::tie(y.tick, y.track, y.pitch, y.id);
    });
    return out;
}

Json noteEventsJson(const std::vector<NoteEvent>& events) {
    Json arr = Json::array();
    auto values = [](const std::optional<NoteValues>& v) {
        if (!v) return Json();
        Json j = Json::object();
        j["duration"] = Json(v->duration);
        j["velocity"] = Json(v->velocity);
        return j;
    };
    for (const NoteEvent& e : events) {
        Json j = Json::object();
        j["id"] = e.id;
        j["track"] = e.track;
        j["channel"] = Json(e.channel);
        j["pitch"] = Json(e.pitch);
        j["tick"] = Json(e.tick);
        j["bar"] = e.bar;
        j["beat"] = e.beat;
        j["offset"] = Json(e.offset);
        j["exact"] = e.exact;
        j["a"] = values(e.a);
        j["b"] = values(e.b);
        arr.push(std::move(j));
    }
    return arr;
}

}  // namespace doc

namespace {

void placeInSong(const Composition& song, Tick tick, ExportRisk& r) {
    const BarPosition p = song.timeMap.tickToBar(tick);
    const Tick beatTicks = std::max<Tick>(1, song.timeMap.ticksPerBeat(p.bar));
    r.tick = tick;
    r.bar = p.bar + 1;
    r.beat = static_cast<int>(p.tickInBar / beatTicks) + 1;
    r.offset = p.tickInBar % beatTicks;
}

}  // namespace

std::vector<ExportRisk> exportRisks(const Composition& song) {
    SmfExportReport report;
    (void)compositionToSmf(song, SmfExportVersion::V3, &report);
    std::vector<ExportRisk> out;
    for (const SmfOverlapRewrite& w : report.rewrites) {
        {  // one per rewrite, so their count is the export report's
            ExportRisk r;
            r.id = "smf.overlap_shortened";
            r.track = w.track;
            r.trackName = w.trackName;
            r.pitch = w.pitch;
            placeInSong(song, w.earlierStart, r);
            r.from = w.earlierEnd;
            r.to = w.earlierNewEnd;
            r.ticksLost = w.earlierEnd - w.earlierNewEnd;
            r.detail = "the note at tick " + std::to_string(w.earlierStart) + " ends at tick " + std::to_string(w.earlierNewEnd) + " instead of " +
                       std::to_string(w.earlierEnd) + " before the same key at tick " + std::to_string(w.laterStart);
            out.push_back(std::move(r));
        }
        if (w.laterNewStart != w.laterStart) {
            ExportRisk r;
            r.id = "smf.overlap_moved";
            r.track = w.track;
            r.trackName = w.trackName;
            r.pitch = w.pitch;
            placeInSong(song, w.laterStart, r);
            r.from = w.laterStart;
            r.to = w.laterNewStart;
            r.ticksLost = w.laterNewStart - w.laterStart;
            r.detail = "the unison double at tick " + std::to_string(w.laterStart) + " restarts at tick " + std::to_string(w.laterNewStart);
            out.push_back(std::move(r));
        }
    }
    for (const SmfKeyApprox& k : report.keyApprox) {
        ExportRisk r;
        r.id = "smf.key_approximated";
        placeInSong(song, k.tick, r);
        r.detail = std::string("the key is written as the ") + (k.writtenMinor ? "minor" : "major") + " signature of its tonic" +
                   (k.modeText ? "; the exact mode is kept in a text event" : "");
        out.push_back(std::move(r));
    }
    for (const SmfTuningGap& g : report.tuningGaps) {
        ExportRisk r;
        r.id = "smf.tuning_gap";
        r.track = g.track;
        r.trackName = g.trackName;
        r.notes = g.notes;
        r.detail = std::to_string(g.notes) + " notes found no free channel for their bend";
        out.push_back(std::move(r));
    }
    return out;
}

Json exportRisksJson(const std::vector<ExportRisk>& risks) {
    Json j = Json::object();
    j["schema"] = kSmfRisksSchema;
    j["writer_version"] = static_cast<int>(SmfExportVersion::V3);
    Json arr = Json::array();
    std::map<std::string, int> counts = {{"smf.overlap_shortened", 0}, {"smf.overlap_moved", 0}, {"smf.key_approximated", 0}, {"smf.tuning_gap", 0}};
    std::string text;
    for (const ExportRisk& r : risks) {
        Json o = Json::object();
        o["id"] = r.id;
        o["track"] = r.track;
        o["track_name"] = r.trackName;
        o["pitch"] = r.pitch;
        o["bar"] = r.bar;
        o["beat"] = r.beat;
        o["offset"] = Json(static_cast<std::int64_t>(r.offset));
        o["tick"] = Json(static_cast<std::int64_t>(r.tick));
        o["from"] = Json(static_cast<std::int64_t>(r.from));
        o["to"] = Json(static_cast<std::int64_t>(r.to));
        o["ticks_lost"] = Json(static_cast<std::int64_t>(r.ticksLost));
        o["notes"] = r.notes;
        o["detail"] = r.detail;
        arr.push(std::move(o));
        ++counts[r.id];
        text += r.id + (r.track >= 0 ? " track " + std::to_string(r.track + 1) + " '" + r.trackName + "'" : std::string()) +
                (r.pitch >= 0 ? " pitch " + std::to_string(r.pitch) : std::string()) + " bar " + std::to_string(r.bar) + " beat " +
                std::to_string(r.beat) + ": " + r.detail + "\n";
    }
    j["risks"] = arr;
    Json c = Json::object();
    c["overlap_shortened"] = counts["smf.overlap_shortened"];
    c["overlap_moved"] = counts["smf.overlap_moved"];
    c["key_approximated"] = counts["smf.key_approximated"];
    c["tuning_gap"] = counts["smf.tuning_gap"];
    j["counts"] = c;
    j["text"] = text;
    return j;
}

}  // namespace mg::midi
