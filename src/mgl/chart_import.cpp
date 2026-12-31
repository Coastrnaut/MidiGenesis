// MG-3714: whole-song MIDI -> MG Chart importer (include/midigenesis/mgl/chart_import.h, specs/3714-*). Qt-free, no I/O.
//
// The chart it writes is CHART 3 with the song's own PPQ (PPQ line), its exact tempo, metre and key map (MAP lines),
// one LANE line per used lane (channel and program) and one TAKE line per used lane and section (literal notes in
// ticks from the section start). Sections start at the song's markers (MG-3729; a note sounding across a start stays in
// the earlier TAKE); other cuts fall on bar lines that no note crosses. Bars follow the song's time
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
#include "midigenesis/core/text.h"
#include "midigenesis/midi/smf.h"

namespace mg::chart {

namespace {

constexpr int kMaxSectionBars = 200;
constexpr int kMaxTakeNotes = 4096;
constexpr const char* kTracksLeftOut = "chart.import.tracks_left_out";  // MG-4264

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
    std::vector<std::string> trackNames;  // per track: its first non-empty track name (MG-3728)
    std::vector<MetaEv> markers;          // MG-3729: FF06 in (tick, track, file) order
    std::vector<midi::LeftOutTrack> leftOut;  // MG-4264: tracks that the header does not name
    std::string leftOutText;
    std::int64_t unreadableNames = 0;  // MG-4869: track names and markers that seem to be Shift JIS
    int unreadableTrack = -1;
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
    // MG-4869: a name as valid UTF-8
    const auto nameText = [&s](const std::vector<std::uint8_t>& data, int track) {
        const std::string raw(data.begin(), data.end());
        if (!text::utf16Text(raw) && text::looksShiftJis(raw) && s.unreadableNames++ == 0) s.unreadableTrack = track;
        return text::fileText(raw);
    };
    s.format = f.format;
    s.ppq = f.division;
    s.tracks = static_cast<int>(f.tracks.size());
    s.trackNames.assign(static_cast<std::size_t>(s.tracks), std::string());
    if (f.tracksLeftOut > 0) {
        s.lose(kTracksLeftOut, s.tracks, -1, static_cast<std::int64_t>(f.tracksLeftOut));
        s.leftOut = f.leftOut;
        s.leftOutText = midi::leftOutTracksText(f);
    }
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
                    // MG-3729: the first non-empty name of a track is accounted for after the lanes are known; any
                    // other name is dropped.
                    auto& name = s.trackNames[static_cast<std::size_t>(ti)];
                    if (name.empty() && !e.data.empty()) name = nameText(e.data, ti);
                    else s.lose("chart.import.track_names_dropped", ti, e.tick);
                } else if (k == 0x06) {
                    const std::string marker = nameText(e.data, ti);
                    s.markers.push_back({e.tick, k, {marker.begin(), marker.end()}, ti, i});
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
    std::stable_sort(s.markers.begin(), s.markers.end(), [](const MetaEv& a, const MetaEv& b) {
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
        while (t < end) {  // MG-3729: a signature at or after the final bar line adds no bar
            if (it != sig.end() && it->first < t) {  // a signature inside the previous bar: does not fit
                musical = false;
                break;
            }
            if (it != sig.end() && it->first == t) m = Metre{it->second.first, it->second.second}, ++it;
            const std::int64_t size = static_cast<std::int64_t>(m.num) * 4 * s.ppq / m.den;
            bars.push_back({t, m, size});
            t += size;
        }
        if (musical && it != sig.end() && it->first < t) musical = false;  // a signature inside the last bar
    }
    if (!musical) {
        bars.clear();
        const std::int64_t size = 4LL * s.ppq;
        for (std::int64_t t = 0; t < end || bars.empty(); t += size) bars.push_back({t, Metre{4, 4}, size});
    }
    return bars;
}

std::string metreText(const Metre& m) { return std::to_string(m.num) + "/" + std::to_string(m.den); }

// MG-3729: a title, section or lane name the chart text can hold: no double quote or line break, nothing the chart
// reader takes as a comment start (";" becomes ",", "//" becomes "/", a "#" before a space goes), spaces trimmed, at
// most 200 bytes, cut at a character boundary.
std::string cleanName(const std::vector<std::uint8_t>& raw) {
    std::string out;
    for (std::size_t i = 0; i < raw.size(); ++i) {
        char c = static_cast<char>(raw[i]);
        if (c == '"' || c == '\r' || c == '\n') continue;
        if (c == '\t') c = ' ';
        if (c == ';') c = ',';
        if (c == '/' && !out.empty() && out.back() == '/') continue;
        if (c == '#' && i + 1 < raw.size() && (raw[i + 1] == ' ' || raw[i + 1] == '\t')) continue;
        out += c;
    }
    std::size_t a = 0, b = out.size();
    while (a < b && out[a] == ' ') ++a;
    while (b > a && out[b - 1] == ' ') --b;
    out = out.substr(a, b - a);
    if (out.size() > 200) {
        std::size_t cut = 200;
        while (cut > 0 && (static_cast<unsigned char>(out[cut]) & 0xC0) == 0x80) --cut;
        out.resize(cut);
        while (!out.empty() && out.back() == ' ') out.pop_back();
    }
    return out;
}

// MG-4869: whether the chart's name differs from the file's name in more than the blanks around it.
bool nameChanged(const std::string& from, const std::string& to) {
    std::string plain = from;
    std::replace(plain.begin(), plain.end(), '\t', ' ');
    return text::trim(plain) != to;
}

struct Placed {
    SrcNote note;
    int lane = 0;  // dialect lane index
};

// MG-3728: lane choice. A piece is the notes of one source track and one channel.
struct Piece {
    int track = 0, channel = 0;
    std::optional<int> program;  // the channel's program at the channel's first note
    std::string name;            // the track's first non-empty name
    std::vector<SrcNote> notes;  // sorted
    std::vector<int> slotOf;     // per note: its same-pitch overlap slot (0 = the primary lane)
    int slots = 0;
    std::vector<int> lanes;      // per slot: the dialect lane index
    std::string from;            // track_name | drum_pitch | program | order
};

std::string lowerTrim(const std::string& in) {
    std::size_t a = 0, b = in.size();
    while (a < b && (in[a] == ' ' || in[a] == '\t')) ++a;
    while (b > a && (in[b - 1] == ' ' || in[b - 1] == '\t')) --b;
    std::string out = in.substr(a, b - a);
    for (char& c : out)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return out;
}

std::string firstWord(const std::string& s) {  // lowercase, up to a space or a comma
    std::string w;
    for (char c : s) {
        if (c == ' ' || c == ',' || c == '\t') {
            if (w.empty()) continue;
            break;
        }
        w += c;
    }
    return w;
}

// The lane a track name names (research R1): the dialect track name, the lane code, or "NN Name" with NN the lane's
// 1-based position and the same first word after the number. -1 when it names none.
int laneOfName(const DialectInfo& info, const std::string& raw) {
    const std::string n = lowerTrim(raw);
    if (n.empty()) return -1;
    for (std::size_t i = 0; i < info.lanes.size(); ++i)
        if (n == lowerTrim(info.lanes[i].trackName) || n == lowerTrim(info.lanes[i].code)) return static_cast<int>(i);
    std::size_t d = 0;
    while (d < n.size() && d < 3 && n[d] >= '0' && n[d] <= '9') ++d;
    if (d == 0 || d > 2 || d >= n.size() || n[d] != ' ') return -1;
    const int number = std::stoi(n.substr(0, d));
    if (number < 1 || number > static_cast<int>(info.lanes.size())) return -1;
    const std::string lane = lowerTrim(info.lanes[static_cast<std::size_t>(number - 1)].trackName);
    const auto sp = lane.find(' ');
    if (sp == std::string::npos) return -1;
    const std::string want = firstWord(lane.substr(sp + 1)), got = firstWord(n.substr(d + 1));
    return !want.empty() && want == got ? number - 1 : -1;
}

// The GM program table (research R2).
std::string laneOfProgram(Dialect d, int p) {
    if (d == Dialect::Funk) {
        if (p <= 3) return "PIANO";
        if (p <= 5) return "EP";
        if (p <= 7) return "CLAV";
        if (p <= 15) return "VIBES";
        if (p <= 23) return "ORGAN";
        if (p <= 26) return "GTR";
        if (p <= 28) return "GTL";
        if (p <= 31) return "GTS";
        if (p <= 37) return "BASS";
        if (p <= 39) return "SYNB";
        if (p <= 51) return "STRINGS";
        if (p <= 54) return "VOX";
        if (p == 55) return "SYNPAD";
        if (p == 56 || p == 59) return "TPT";
        if (p <= 58) return "BONE";
        if (p <= 63) return "SYNPAD";
        if (p == 66) return "SOLO";
        if (p <= 71) return "SAX";
        if (p == 85) return "TALK";
        if (p <= 87) return "LEAD";
        if (p <= 95) return "SYNPAD";
        if (p <= 103) return "FX";
        if (p <= 111) return "GTR";
        if (p <= 119) return "PERC";
        return "FX";
    }
    if (p <= 15) return "PIANO";
    if (p <= 23) return "PAD";
    if (p <= 28) return "CLEAN";
    if (p <= 30) return "GTL";
    if (p == 31) return "GTS";
    if (p <= 37) return "BASS";
    if (p <= 39) return "SEQ";
    if (p <= 51) return "STRINGS";
    if (p <= 54) return "CHOIR";
    if (p <= 63) return "STAB";
    if (p <= 79) return "LEAD2";
    if (p <= 87) return "LEAD";
    if (p <= 95) return "PAD";
    if (p <= 103) return "DRONE";
    if (p <= 111) return "CLEAN";
    if (p <= 119) return "METAL";
    return "RISE";
}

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

    // Lanes (MG-3728): pieces by (track, channel); each piece's primary lane from its track name, then its drum pitch
    // or program, then the pool order; same-pitch overlaps of a piece take further lanes from the pools afterwards.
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
    std::map<int, std::optional<int>> channelProgram;
    for (const auto& p : parts) channelProgram[p.channel] = p.program;
    std::vector<Piece> pieces;
    {
        std::map<std::pair<int, int>, Piece> by;
        for (const auto& n : song.notes) {
            auto& pc = by[{n.track, n.channel}];
            pc.track = n.track, pc.channel = n.channel;
            pc.notes.push_back(n);
        }
        for (auto& [key, pc] : by) {
            std::stable_sort(pc.notes.begin(), pc.notes.end());
            pc.program = channelProgram[pc.channel];
            pc.name = song.trackNames[static_cast<std::size_t>(pc.track)];
            std::vector<std::map<int, std::int64_t>> ends;  // per slot: pitch -> last end
            for (const auto& n : pc.notes) {
                int slot = -1;
                for (std::size_t k = 0; k < ends.size() && slot < 0; ++k) {
                    auto it = ends[k].find(n.pitch);
                    if (it == ends[k].end() || it->second <= n.onset) slot = static_cast<int>(k);
                }
                if (slot < 0) slot = static_cast<int>(ends.size()), ends.emplace_back();
                ends[static_cast<std::size_t>(slot)][n.pitch] = n.onset + n.duration;
                pc.slotOf.push_back(slot);
            }
            pc.slots = static_cast<int>(ends.size());
            pc.lanes.assign(static_cast<std::size_t>(pc.slots), -1);
            pieces.push_back(std::move(pc));
        }
    }
    std::map<std::string, std::pair<std::int64_t, int>> diagnostics;  // code -> (count, first track)
    const auto diagnose = [&](const std::string& code, int track) {
        auto& d = diagnostics[code];
        if (d.first++ == 0) d.second = track;
    };
    // MG-4869: each name that the chart text can't hold as it is, once; `to` is empty when the chart takes a name of its own
    Json namesChanged = Json::array();
    std::set<std::pair<std::string, std::string>> namesListed;
    const auto nameFor = [&](const char* kind, const std::string& from, int track) {
        const std::string to = cleanName({from.begin(), from.end()});
        if (nameChanged(from, to) && namesListed.insert({kind, from}).second) {
            namesChanged.push(JsonObject{{"kind", kind}, {"from", text::cutBetweenLetters(from, 1000)}, {"to", to}});
            diagnose("chart.import.names_changed", track);
        }
        return to;
    };
    const auto tooMany = [&](const Piece& pc) {
        return refuse("chart.import.too_many_lanes",
                      "the parts and their same-pitch overlaps need more than the " + std::to_string(info.lanes.size()) +
                          " lanes of the dialect", pc.track, pc.notes.front().onset);
    };
    for (auto& pc : pieces) {  // 1: the track name
        const int li = laneOfName(info, pc.name);
        if (li >= 0 && !taken.count(li)) taken.insert(li), pc.lanes[0] = li, pc.from = "track_name";
    }
    for (auto& pc : pieces) {  // 2: the drum pitch or the program
        if (pc.lanes[0] >= 0) continue;
        const bool drum = pc.channel == kPercussionChannel;
        std::string code;
        if (drum) {
            std::map<int, int> count;
            for (const auto& n : pc.notes) ++count[n.pitch];
            int best = -1, most = 0;
            for (const auto& [pitch, c] : count)
                if (c > most) best = pitch, most = c;
            code = info.drumLaneOfPitch(best);
        } else if (pc.program) {
            code = laneOfProgram(options.dialect, *pc.program);
        }
        const int li = code.empty() ? -1 : info.laneIndex(code);
        if (li >= 0 && !taken.count(li)) {
            taken.insert(li), pc.lanes[0] = li, pc.from = drum ? "drum_pitch" : "program";
            diagnose("chart.import.lane_by_program", pc.track);
        }
    }
    for (auto& pc : pieces) {  // 3: the pool order
        if (pc.lanes[0] >= 0) continue;
        pc.lanes[0] = takeLane(pc.channel == kPercussionChannel);
        if (pc.lanes[0] < 0) return tooMany(pc);
        pc.from = "order";
        diagnose("chart.import.lane_by_order", pc.track);
    }
    for (auto& pc : pieces)  // same-pitch overlaps
        for (int k = 1; k < pc.slots; ++k) {
            pc.lanes[static_cast<std::size_t>(k)] = takeLane(pc.channel == kPercussionChannel);
            if (pc.lanes[static_cast<std::size_t>(k)] < 0) return tooMany(pc);
        }
    std::vector<Placed> placed;
    std::map<int, std::pair<int, std::optional<int>>> laneMidi;  // lane -> (channel, program)
    Json partsJson = Json::array();
    for (const auto& pc : pieces) {
        for (std::size_t i = 0; i < pc.notes.size(); ++i) {
            if (pc.notes[i].duration < 0) continue;  // not produced by the pairing
            placed.push_back({pc.notes[i], pc.lanes[static_cast<std::size_t>(pc.slotOf[i])]});
        }
        Json codes = Json::array();
        for (int li : pc.lanes) {
            codes.push(Json(info.lanes[static_cast<std::size_t>(li)].code));
            laneMidi[li] = {pc.channel, pc.program};
        }
        partsJson.push(JsonObject{{"track", pc.track}, {"track_name", pc.name.empty() ? Json(nullptr) : Json(pc.name)},
                                  {"channel", pc.channel + 1}, {"program", pc.program ? Json(*pc.program) : Json(nullptr)},
                                  {"drum", pc.channel == kPercussionChannel}, {"notes", static_cast<std::int64_t>(pc.notes.size())},
                                  {"lane_from", pc.from}, {"lanes", codes}});
    }
    rep["parts"] = partsJson;

    // Bars and sections.
    // MG-3729: bars cover the onsets; a note end or map event at most four quarter notes past the last bar line lies in
    // the export's end-of-track tail and needs no bar of its own. Anything later: bars cover every end, as before.
    std::int64_t needOn = 1, needAll = 1;
    for (const auto& n : song.notes) needOn = std::max(needOn, n.onset + 1), needAll = std::max({needAll, n.onset + n.duration, n.onset + 1});
    for (const auto& e : song.map) needAll = std::max(needAll, e.tick);
    for (const auto& m : song.markers) needOn = std::max(needOn, m.tick + 1), needAll = std::max(needAll, m.tick + 1);  // no marker is dropped
    auto bars = layBars(song, needOn);
    if (needAll > bars.back().start + bars.back().size + 4LL * song.ppq) bars = layBars(song, needAll);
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
    // Sections (MG-3729, amended 2026-12-19 (b)): each marker starts a section at exactly its bar line; an off-grid
    // marker moves to the nearest bar line (earlier on a tie, or when the later line is the song end). A start never
    // moves for a note sounding across it: the note stays in the earlier section (counted below). Markers on a bar
    // line already taken merge into the first (loss markers_merged). Each segment is then cut by the size limits.
    struct Start {
        std::size_t bar;
        std::string name;
    };
    std::vector<Start> marks;
    {
        std::set<std::size_t> takenBars;
        for (const auto& m : song.markers) {
            const auto up = static_cast<std::size_t>(std::lower_bound(starts.begin(), starts.end(), m.tick) - starts.begin());
            std::size_t b = up;
            if (up >= nb || starts[up] != m.tick) {  // off the grid (up > 0: starts[0] = 0 <= tick)
                b = up - 1;
                if (up < nb && starts[up] - m.tick < m.tick - starts[up - 1]) b = up;
                diagnose("chart.import.marker_moved", m.track);
            }
            if (!takenBars.insert(b).second) {
                song.lose("chart.import.markers_merged", m.track, m.tick);
                continue;
            }
            marks.push_back({b, nameFor("section", {m.data.begin(), m.data.end()}, m.track)});
        }
    }
    if (song.markers.empty()) diagnose("chart.import.no_markers", -1);
    std::vector<Start> segments;
    if (marks.empty() || marks.front().bar > 0) segments.push_back({0, std::string()});
    for (const auto& m : marks) segments.push_back(m);
    struct Sec {
        std::size_t b0, b1;
        std::string name;
    };
    std::vector<Sec> sections;  // [first bar, end bar)
    for (std::size_t si = 0; si < segments.size(); ++si) {
        const std::size_t segEnd = si + 1 < segments.size() ? segments[si + 1].bar : nb;
        int piece = 0;
        for (std::size_t b0 = segments[si].bar; b0 < segEnd;) {
            std::map<int, int> count;
            std::size_t best = 0;
            for (std::size_t b = b0 + 1; b <= segEnd && b - b0 <= static_cast<std::size_t>(kMaxSectionBars); ++b) {
                bool full = false;
                for (const auto& [li, c] : perBar[b - 1])
                    if ((count[li] += c) > kMaxTakeNotes) full = true;
                if (full) break;
                if (b == segEnd || !crossed[b]) best = b;
            }
            if (best == 0)
                return refuse("chart.import.no_section_cut",
                              "no bar line within " + std::to_string(kMaxSectionBars) + " bars from tick " + std::to_string(bars[b0].start) +
                                  " is free of sounding notes (or one lane has over " + std::to_string(kMaxTakeNotes) + " notes there)",
                              -1, bars[b0].start);
            ++piece;
            std::string name = segments[si].name;
            if (name.empty()) name = "Part " + std::to_string(sections.size() + 1);
            else if (piece > 1) name += " " + std::to_string(piece);
            sections.push_back({b0, best, name});
            b0 = best;
        }
    }

    // MG-3729: notes sounding across a section start stay in the earlier section's TAKE; each is counted once.
    {
        std::vector<std::int64_t> secStarts;
        for (std::size_t i = 1; i < sections.size(); ++i) secStarts.push_back(bars[sections[i].b0].start);
        for (const auto& pl : placed) {
            const auto it = std::upper_bound(secStarts.begin(), secStarts.end(), pl.note.onset);
            if (it != secStarts.end() && *it < pl.note.onset + pl.note.duration) diagnose("chart.import.notes_cross_section", pl.note.track);
        }
    }

    // Title (MG-3729): the caller's, else track 0's first name, else "Imported MIDI".
    std::string title = nameFor("title", options.title, -1);
    if (title.empty() && song.tracks > 0) title = nameFor("title", song.trackNames[0], 0);
    const bool titleFromTrack0 = options.title.empty() && !title.empty();
    if (title.empty()) {
        title = "Imported MIDI";
        diagnose("chart.import.no_title", -1);
    }

    // Lane names (MG-3729) and the track names they keep.
    std::map<int, std::string> laneName;
    std::set<int> namedTracks;
    for (const auto& pc : pieces) {
        namedTracks.insert(pc.track);
        const std::string n = nameFor("lane", pc.name, pc.track);
        if (!n.empty() && n != info.lanes[static_cast<std::size_t>(pc.lanes[0])].trackName && !laneName.count(pc.lanes[0]))
            laneName[pc.lanes[0]] = n;
    }
    for (int ti = 0; ti < song.tracks; ++ti) {
        const auto& n = song.trackNames[static_cast<std::size_t>(ti)];
        if (n.empty() || namedTracks.count(ti) || (ti == 0 && titleFromTrack0)) continue;
        bool written = false;  // a track without notes: kept when the export writes a lane without notes under that name
        for (std::size_t i = 0; i < info.lanes.size(); ++i)
            if (info.lanes[i].trackName == n && !laneMidi.count(static_cast<int>(i))) written = true;
        if (!written) song.lose("chart.import.track_names_dropped", ti, 0);
    }
    if (song.unreadableNames > 0) diagnostics["chart.import.text_unreadable"] = {song.unreadableNames, song.unreadableTrack};
    if (namesChanged.size() > 0) rep["names_changed"] = namesChanged;
    {
        Json diags = Json::array();
        for (const auto& [code, d] : diagnostics) diags.push(JsonObject{{"code", code}, {"count", d.first}, {"track", d.second}});
        rep["diagnostics"] = diags;
    }

    // The chart text.
    std::ostringstream o;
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
        if (laneName.count(li)) o << " name=\"" << laneName.at(li) << "\"";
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
    for (const auto& [b0, b1, secName] : sections) {
        const std::int64_t s0 = bars[b0].start, s1 = b1 < nb ? bars[b1].start : songEnd;
        o << "SECTION \"" << secName << "\" bars=" << (b1 - b0) << " metre=" << metreText(bars[b0].metre) << "\n";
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
    for (const auto& [code, l] : song.losses) {
        Json loss = JsonObject{{"code", code}, {"count", l.count}, {"track", l.track}, {"tick", l.tick}};
        if (code == kTracksLeftOut) {
            Json names = Json::array();
            for (const auto& t : song.leftOut) names.push(JsonObject{{"name", t.name}, {"number", t.number}});
            loss["left_out"] = names;
        }
        losses.push(loss);
    }
    rep["losses"] = losses;
    rep["sections"] = static_cast<std::int64_t>(sections.size());
    rep["bars"] = static_cast<std::int64_t>(nb);
    rep["chart_bytes"] = static_cast<std::int64_t>(r.chart.size());
    rep["chart_sha256"] = sha256Hex(r.chart);
    r.report = Json(rep);
    r.leftOutTracks = song.leftOutText;
    return r;
}

}  // namespace mg::chart
