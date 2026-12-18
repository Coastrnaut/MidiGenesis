// MG-3714: whole-song MIDI -> MG Chart importer (include/midigenesis/mgl/chart_import.h, specs/3714-*). Qt-free, no I/O.
//
// The chart it writes is CHART 3 with the song's own PPQ (PPQ line), its exact tempo, metre and key map (MAP lines),
// one LANE line per used lane (channel and program) and one TAKE line per used lane and section (literal notes in
// ticks from the section start). Sections are cut at bar lines that no note crosses. Bars follow the song's time
// signatures when they can (every signature on a bar line, a bar a whole number of ticks); otherwise they are plain
// containers of four quarters, and the MAP lines still carry the real signatures.
#include "midigenesis/mgl/chart_import.h"

#include <algorithm>
#include <deque>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <tuple>
#include <utility>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"

namespace mg::chart {

namespace {

constexpr int kMaxSectionBars = 200;
constexpr int kMaxTakeNotes = 4096;

struct SrcNote {
    std::int64_t onset = 0, duration = 0;
    int pitch = 0, velocity = 0, channel = 0, track = 0;
    bool operator<(const SrcNote& o) const {
        return std::tie(onset, pitch, duration, velocity, track) < std::tie(o.onset, o.pitch, o.duration, o.velocity, o.track);
    }
};

struct MetaEv {
    std::int64_t tick = 0;
    int kind = 0;
    std::vector<std::uint8_t> data;
    int track = 0;
    std::size_t index = 0;
};

struct ProgramEv {
    std::int64_t tick = 0;
    int track = 0;
    std::size_t index = 0;
    int channel = 0, program = 0;
};

struct Loss {
    std::int64_t count = 0;
    int track = -1;
    std::int64_t tick = -1;
};

// Everything the importer and its self-check read from one file.
struct Song {
    int format = 1, ppq = 480, tracks = 0;
    std::vector<SrcNote> notes;
    std::vector<MetaEv> map;  // 0x51, 0x58, 0x59 in (tick, track, file) order
    std::vector<ProgramEv> programs;
    std::map<std::string, Loss> losses;
    std::string trackName;  // first non-empty track name (for the title)
    void lose(const std::string& code, int track, std::int64_t tick, std::int64_t n = 1) {
        auto& l = losses[code];
        if (l.count == 0) l.track = track, l.tick = tick;
        l.count += n;
    }
};

// Reads a file with first in, first out note pairing per track, channel and pitch (as src/midi/note_events.cpp).
Result<Song> readSong(const std::vector<std::uint8_t>& bytes) {
    auto smf = midi::readSmf(bytes);
    if (!smf) return Error{smf.error().code, smf.error().message};
    const auto& f = smf.value();
    if (f.format != 0 && f.format != 1) return Error{"midi.format", "SMF format " + std::to_string(f.format) + " is not read"};
    Song s;
    s.format = f.format;
    s.ppq = f.division;
    s.tracks = static_cast<int>(f.tracks.size());
    for (int ti = 0; ti < s.tracks; ++ti) {
        const auto& events = f.tracks[static_cast<std::size_t>(ti)].events;
        std::map<std::pair<int, int>, std::deque<std::pair<std::int64_t, int>>> open;
        std::int64_t last = 0;
        for (std::size_t i = 0; i < events.size(); ++i) {
            const auto& e = events[i];
            last = std::max<std::int64_t>(last, e.tick);
            if (e.isMeta()) {
                const int k = e.metaType;
                if ((k == 0x51 && e.data.size() == 3) || (k == 0x58 && e.data.size() == 4) || (k == 0x59 && e.data.size() == 2))
                    s.map.push_back({e.tick, k, e.data, ti, i});
                else if (k == 0x2F) continue;
                else if (k == 0x03) {
                    if (s.trackName.empty() && !e.data.empty()) s.trackName.assign(e.data.begin(), e.data.end());
                    s.lose("chart.import.track_names_dropped", ti, e.tick);
                } else if (k >= 0x01 && k <= 0x07 && k != 0x03) s.lose("chart.import.text_dropped", ti, e.tick);
                else s.lose("chart.import.meta_dropped", ti, e.tick);
                continue;
            }
            if (e.isSysEx()) {
                s.lose("chart.import.sysex_dropped", ti, e.tick);
                continue;
            }
            const int ch = e.channel();
            switch (e.kind()) {
            case 0x90:
                if (e.data.size() >= 2 && e.data[1] > 0) {
                    open[{ch, e.data[0]}].push_back({e.tick, e.data[1]});
                    break;
                }
                [[fallthrough]];
            case 0x80: {
                if (e.data.empty()) break;
                if (e.kind() == 0x80 && e.data.size() >= 2 && e.data[1] != 0 && e.data[1] != 64)
                    s.lose("chart.import.release_velocity_dropped", ti, e.tick);
                auto& q = open[{ch, e.data[0]}];
                if (q.empty()) {
                    s.lose("chart.import.unmatched_note_off", ti, e.tick);
                    break;
                }
                s.notes.push_back({q.front().first, e.tick - q.front().first, e.data[0], q.front().second, ch, ti});
                q.pop_front();
                break;
            }
            case 0xB0: s.lose("chart.import.controllers_dropped", ti, e.tick); break;
            case 0xE0: s.lose("chart.import.pitch_bend_dropped", ti, e.tick); break;
            case 0xA0:
            case 0xD0: s.lose("chart.import.aftertouch_dropped", ti, e.tick); break;
            case 0xC0:
                if (!e.data.empty()) s.programs.push_back({e.tick, ti, i, ch, e.data[0]});
                break;
            default: break;
            }
        }
        for (auto& [key, q] : open)  // an unterminated note ends at its track's last tick
            for (const auto& [onset, vel] : q) {
                s.lose("chart.import.unterminated_note", ti, onset);
                s.notes.push_back({onset, last - onset, key.second, vel, key.first, ti});
            }
    }
    std::stable_sort(s.map.begin(), s.map.end(), [](const MetaEv& a, const MetaEv& b) {
        return std::tie(a.tick, a.track, a.index) < std::tie(b.tick, b.track, b.index);
    });
    std::stable_sort(s.programs.begin(), s.programs.end(), [](const ProgramEv& a, const ProgramEv& b) {
        return std::tie(a.tick, a.track, a.index) < std::tie(b.tick, b.track, b.index);
    });
    return s;
}

struct Part {
    int channel = 0;
    std::optional<int> program;
    std::vector<SrcNote> notes;  // sorted
};

// Parts by channel; the program in effect at the channel's first note. `dropped` counts the other program changes.
std::vector<Part> partsOf(const Song& s, std::map<std::string, Loss>* losses) {
    std::map<int, Part> by;
    for (const auto& n : s.notes) {
        auto& p = by[n.channel];
        p.channel = n.channel;
        p.notes.push_back(n);
    }
    std::vector<Part> out;
    for (auto& [ch, p] : by) {
        std::stable_sort(p.notes.begin(), p.notes.end());
        out.push_back(std::move(p));
    }
    std::set<std::size_t> used;
    for (auto& p : out) {
        const std::int64_t first = p.notes.front().onset;
        std::optional<std::size_t> at;
        for (std::size_t i = 0; i < s.programs.size(); ++i)
            if (s.programs[i].channel == p.channel && s.programs[i].tick <= first) at = i;
        if (at) p.program = s.programs[*at].program, used.insert(*at);
    }
    if (losses)
        for (std::size_t i = 0; i < s.programs.size(); ++i)
            if (!used.count(i)) {
                auto& l = (*losses)["chart.import.program_change_dropped"];
                if (l.count == 0) l.track = s.programs[i].track, l.tick = s.programs[i].tick;
                ++l.count;
            }
    return out;
}

struct Bar {
    std::int64_t start = 0;
    Metre metre;
    std::int64_t size = 0;
};

bool chartMetre(int num, int den, int ppq) {
    return num >= 1 && num <= 255 && (den == 2 || den == 4 || den == 8 || den == 16) && (static_cast<std::int64_t>(num) * 4 * ppq) % den == 0;
}

// Bars covering [0, end): the song's time signatures when they all fit, else containers of four quarters.
std::vector<Bar> layBars(const Song& s, std::int64_t end) {
    std::map<std::int64_t, std::pair<int, int>> sig;  // the last signature at a tick counts
    for (const auto& e : s.map)
        if (e.kind == 0x58) sig[e.tick] = {e.data[0], e.data[1] <= 30 ? (1 << e.data[1]) : 0};
    bool musical = true;
    for (const auto& [t, nd] : sig) musical = musical && chartMetre(nd.first, nd.second, s.ppq);
    std::vector<Bar> bars;
    if (musical) {
        Metre m{4, 4};
        auto it = sig.begin();
        std::int64_t t = 0;
        while (t < end || it != sig.end()) {
            if (it != sig.end() && it->first < t) {  // a signature inside the last bar: does not fit
                musical = false;
                break;
            }
            if (it != sig.end() && it->first == t) m = Metre{it->second.first, it->second.second}, ++it;
            const std::int64_t size = static_cast<std::int64_t>(m.num) * 4 * s.ppq / m.den;
            bars.push_back({t, m, size});
            t += size;
        }
    }
    if (!musical) {
        bars.clear();
        const std::int64_t size = 4LL * s.ppq;
        for (std::int64_t t = 0; t < end || bars.empty(); t += size) bars.push_back({t, Metre{4, 4}, size});
    }
    return bars;
}

std::string metreText(const Metre& m) { return std::to_string(m.num) + "/" + std::to_string(m.den); }

struct Placed {
    SrcNote note;
    int lane = 0;  // dialect lane index
};

}  // namespace

ImportResult importMidi(const std::vector<std::uint8_t>& bytes, const ImportOptions& options) {
    ImportResult r;
    JsonObject rep{{"schema", "mg.chart.import/1"}, {"source_sha256", sha256Hex(bytes)}, {"dialect", dialectName(options.dialect)}};
    const auto refuse = [&](const std::string& code, const std::string& message, int track, std::int64_t tick) {
        r.refusalCode = code;
        r.refusalMessage = message;
        rep["refusal"] = JsonObject{{"code", code}, {"message", message}, {"track", track}, {"tick", tick}};
        r.report = Json(rep);
        r.chart.clear();
        return r;
    };
    auto read = readSong(bytes);
    if (!read) return refuse("chart.import.parse_failed", read.error().code + ": " + read.error().message, -1, -1);
    Song song = std::move(read).take();
    rep["source_format"] = song.format;
    rep["source_ppq"] = song.ppq;
    if (song.notes.empty()) return refuse("chart.import.no_notes", "the file has no notes", -1, -1);
    auto parts = partsOf(song, &song.losses);

    // Lanes: drum parts take the dialect's drum lanes first, the others its other lanes; overlaps of one pitch go to
    // further lanes of the same part.
    const DialectInfo& info = dialectInfo(options.dialect);
    std::vector<int> drumPool, otherPool;
    for (std::size_t i = 0; i < info.lanes.size(); ++i) {
        const bool drum = std::find(info.drumLanes.begin(), info.drumLanes.end(), info.lanes[i].code) != info.drumLanes.end();
        (drum ? drumPool : otherPool).push_back(static_cast<int>(i));
    }
    std::set<int> taken;
    const auto takeLane = [&](bool drum) -> int {
        for (const auto* pool : drum ? std::vector<const std::vector<int>*>{&drumPool, &otherPool}
                                     : std::vector<const std::vector<int>*>{&otherPool, &drumPool})
            for (int li : *pool)
                if (!taken.count(li)) {
                    taken.insert(li);
                    return li;
                }
        return -1;
    };
    std::vector<Placed> placed;
    std::map<int, std::pair<int, std::optional<int>>> laneMidi;  // lane -> (channel, program)
    Json partsJson = Json::array();
    for (const auto& p : parts) {
        std::vector<std::pair<int, std::map<int, std::int64_t>>> lanes;  // (lane, pitch -> last end)
        for (const auto& n : p.notes) {
            if (n.duration < 0) continue;  // not produced by the pairing
            int chosen = -1;
            for (auto& [li, ends] : lanes) {
                auto it = ends.find(n.pitch);
                if (it == ends.end() || it->second <= n.onset) {
                    ends[n.pitch] = n.onset + n.duration;
                    chosen = li;
                    break;
                }
            }
            if (chosen < 0) {
                chosen = takeLane(p.channel == kPercussionChannel);
                if (chosen < 0)
                    return refuse("chart.import.too_many_lanes",
                                  "the parts and their same-pitch overlaps need more than the " + std::to_string(info.lanes.size()) +
                                      " lanes of the dialect", n.track, n.onset);
                lanes.push_back({chosen, {{n.pitch, n.onset + n.duration}}});
                laneMidi[chosen] = {p.channel, p.program};
            }
            placed.push_back({n, chosen});
        }
        Json codes = Json::array();
        for (const auto& [li, ends] : lanes) codes.push(Json(info.lanes[static_cast<std::size_t>(li)].code));
        partsJson.push(JsonObject{{"channel", p.channel + 1}, {"program", p.program ? Json(*p.program) : Json(nullptr)},
                                  {"drum", p.channel == kPercussionChannel}, {"notes", static_cast<std::int64_t>(p.notes.size())},
                                  {"lanes", codes}});
    }
    rep["parts"] = partsJson;

    // Bars and sections.
    std::int64_t need = 1;
    for (const auto& n : song.notes) need = std::max({need, n.onset + n.duration, n.onset + 1});
    for (const auto& e : song.map) need = std::max(need, e.tick);
    const auto bars = layBars(song, need);
    const std::size_t nb = bars.size();
    const std::int64_t songEnd = bars.back().start + bars.back().size;
    // crossed[b]: a note sounds across the bar line at the start of bar b (b = nb is the song end, never crossed).
    std::vector<int> crossDiff(nb + 2, 0);
    std::vector<std::int64_t> starts;
    for (const auto& b : bars) starts.push_back(b.start);
    std::vector<std::map<int, int>> perBar(nb);  // notes per lane starting in each bar
    for (const auto& pl : placed) {
        const auto& n = pl.note;
        const auto first = std::upper_bound(starts.begin(), starts.end(), n.onset) - starts.begin();       // lines > onset
        const auto last = std::lower_bound(starts.begin(), starts.end(), n.onset + n.duration) - starts.begin();  // lines < end
        if (first < last) ++crossDiff[static_cast<std::size_t>(first)], --crossDiff[static_cast<std::size_t>(last)];
        ++perBar[static_cast<std::size_t>(first - 1)][pl.lane];
    }
    std::vector<bool> crossed(nb + 1, false);
    int run = 0;
    for (std::size_t b = 0; b < nb; ++b) {
        run += crossDiff[b];
        crossed[b] = run != 0;
    }
    std::vector<std::pair<std::size_t, std::size_t>> sections;  // [first bar, end bar)
    for (std::size_t b0 = 0; b0 < nb;) {
        std::map<int, int> count;
        std::size_t best = 0;
        for (std::size_t b = b0 + 1; b <= nb && b - b0 <= static_cast<std::size_t>(kMaxSectionBars); ++b) {
            bool full = false;
            for (const auto& [li, c] : perBar[b - 1])
                if ((count[li] += c) > kMaxTakeNotes) full = true;
            if (full) break;
            if (b == nb || !crossed[b]) best = b;
        }
        if (best == 0)
            return refuse("chart.import.no_section_cut",
                          "no bar line within " + std::to_string(kMaxSectionBars) + " bars from tick " + std::to_string(bars[b0].start) +
                              " is free of sounding notes (or one lane has over " + std::to_string(kMaxTakeNotes) + " notes there)",
                          -1, bars[b0].start);
        sections.push_back({b0, best});
        b0 = best;
    }

    // The chart text.
    std::ostringstream o;
    std::string title = options.title;
    std::erase(title, '"');
    std::erase(title, '\n');
    std::erase(title, '\r');
    o << "CHART 3\n# Imported from MIDI by midigenesis chart-import (MG-3714); source sha256 " << sha256Hex(bytes) << "\n";
    o << "SONG \"" << title << "\"\n";
    o << "PPQ " << song.ppq << "\n";
    o << "METRE " << metreText(bars.front().metre) << "\n";
    o << "MAP exact\n";
    for (const auto& e : song.map) {
        if (e.kind == 0x51)
            o << "MAP TEMPO " << e.tick << " " << ((e.data[0] << 16) | (e.data[1] << 8) | e.data[2]) << "\n";
        else if (e.kind == 0x58) {
            if (e.data[1] > 30) {
                song.lose("chart.import.meta_dropped", e.track, e.tick);
                continue;
            }
            o << "MAP METRE " << e.tick << " " << static_cast<int>(e.data[0]) << "/" << (1LL << e.data[1]) << " "
              << static_cast<int>(e.data[2]) << " " << static_cast<int>(e.data[3]) << "\n";
        } else
            o << "MAP KEY " << e.tick << " " << static_cast<int>(static_cast<std::int8_t>(e.data[0])) << " " << static_cast<int>(e.data[1]) << "\n";
    }
    for (const auto& [li, cp] : laneMidi) {
        o << "LANE " << info.lanes[static_cast<std::size_t>(li)].code << " channel=" << cp.first + 1;
        if (cp.second) o << " program=" << *cp.second;
        o << "\n";
    }
    std::vector<std::vector<const Placed*>> laneNotes(info.lanes.size());
    {
        std::vector<const Placed*> all;
        for (const auto& pl : placed) all.push_back(&pl);
        std::stable_sort(all.begin(), all.end(), [](const Placed* a, const Placed* b) { return a->note < b->note; });
        for (const auto* pl : all) laneNotes[static_cast<std::size_t>(pl->lane)].push_back(pl);
    }
    std::vector<std::size_t> cursor(info.lanes.size(), 0);
    int k = 0;
    for (const auto& [b0, b1] : sections) {
        const std::int64_t s0 = bars[b0].start, s1 = b1 < nb ? bars[b1].start : songEnd;
        o << "SECTION \"Part " << ++k << "\" bars=" << (b1 - b0) << " metre=" << metreText(bars[b0].metre) << "\n";
        for (std::size_t b = b0 + 1; b < b1;) {  // METRE lines for runs of bars that differ from the section's first
            std::size_t e = b;
            while (e < b1 && bars[e].metre == bars[b].metre) ++e;
            if (!(bars[b].metre == bars[b0].metre))
                o << "METRE " << (b - b0 + 1) << "-" << (e - b0) << " " << metreText(bars[b].metre) << "\n";
            b = e;
        }
        for (std::size_t li = 0; li < info.lanes.size(); ++li) {
            auto& c = cursor[li];
            const auto& ns = laneNotes[li];
            if (c >= ns.size() || ns[c]->note.onset >= s1) continue;
            o << "TAKE " << info.lanes[li].code;
            while (c < ns.size() && ns[c]->note.onset < s1) {
                const auto& n = ns[c]->note;
                o << " " << (n.onset - s0) << " " << n.duration << " " << n.pitch << " " << n.velocity;
                ++c;
            }
            o << "\n";
        }
    }
    o << "END OF SONG\n";
    r.chart = o.str();
    if (r.chart.size() > options.maxChartBytes)
        return refuse("chart.import.too_large",
                      "the chart would be " + std::to_string(r.chart.size()) + " bytes, over " + std::to_string(options.maxChartBytes), -1, -1);

    // Self-check: export the chart and compare (FR-007).
    if (options.editChart) options.editChart(r.chart);
    const auto mismatch = [&](const std::string& what) { return refuse("chart.import.roundtrip_mismatch", what, -1, -1); };
    ExpandOptions eo;
    eo.credit = "MG Chart";
    auto compiled = compileChart(r.chart, options.dialect, eo);
    if (!compiled) return mismatch("the chart does not build: " + compiled.error().message);
    for (const auto& p : compiled.value().doc.problems)
        if (p.severity == Severity::Error) return mismatch("the chart does not read: " + p.text());
    auto back = readSong(compiled.value().smf);
    if (!back) return mismatch("the exported MIDI does not read: " + back.error().message);
    const Song& b = back.value();
    if (b.ppq != song.ppq) return mismatch("PPQ differs");
    const auto mapKey = [](const std::vector<MetaEv>& m) {
        std::vector<std::tuple<std::int64_t, int, std::vector<std::uint8_t>>> v;
        for (const auto& e : m) v.emplace_back(e.tick, e.kind, e.data);
        std::stable_sort(v.begin(), v.end());
        return v;
    };
    std::vector<MetaEv> srcMap;
    for (const auto& e : song.map)
        if (!(e.kind == 0x58 && e.data[1] > 30)) srcMap.push_back(e);
    if (mapKey(srcMap) != mapKey(b.map)) return mismatch("the tempo, metre or key map differs");
    const auto backParts = partsOf(b, nullptr);
    if (backParts.size() != parts.size()) return mismatch("the number of parts differs");
    for (std::size_t i = 0; i < parts.size(); ++i) {
        const auto key = [](const std::vector<SrcNote>& ns) {
            std::vector<std::tuple<std::int64_t, std::int64_t, int, int>> v;
            for (const auto& n : ns) v.emplace_back(n.onset, n.duration, n.pitch, n.velocity);
            std::stable_sort(v.begin(), v.end());
            return v;
        };
        if (backParts[i].channel != parts[i].channel || backParts[i].program != parts[i].program)
            return mismatch("part " + std::to_string(i + 1) + " has another channel or program");
        if (key(backParts[i].notes) != key(parts[i].notes))
            return mismatch("the notes of channel " + std::to_string(parts[i].channel + 1) + " differ");
    }

    Json losses = Json::array();
    for (const auto& [code, l] : song.losses)
        losses.push(JsonObject{{"code", code}, {"count", l.count}, {"track", l.track}, {"tick", l.tick}});
    rep["losses"] = losses;
    rep["sections"] = static_cast<std::int64_t>(sections.size());
    rep["bars"] = static_cast<std::int64_t>(nb);
    rep["chart_bytes"] = static_cast<std::int64_t>(r.chart.size());
    rep["chart_sha256"] = sha256Hex(r.chart);
    r.report = Json(rep);
    return r;
}

}  // namespace mg::chart
