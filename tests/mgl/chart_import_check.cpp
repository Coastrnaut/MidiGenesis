// MG-3714: whole-song MIDI -> MG Chart importer (specs/3714-*). Planted fixtures only, built here byte by byte; no
// dataset file is read. Each round-trip fixture is imported, the chart exported with the product's chart compiler,
// and both files compared by this test's own reader: per part (channel, program at the first note, drum flag) the
// multiset of (pitch, onset, duration, velocity) at the source PPQ, plus the tempo, time-signature and key events at
// their ticks. Also: one planted file per refusal code, the report-only codes, byte-identical reruns, the CHART 3
// LANE / PPQ / MAP lines and their refusals, and a 10,000-note song under 5 seconds. Qt-free (mg_core), no I/O.
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <deque>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_import.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
using namespace mg::chart;

namespace {

int gFail = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("chart_import_check: FAIL %s\n", what.c_str());
        ++gFail;
    }
}

// ---------------- a tiny SMF writer (events in the order given; delta times from absolute ticks) ----------------
struct Ev {
    long long tick;
    std::vector<std::uint8_t> bytes;  // status and data, or FF type len data, or F0 len data
};
struct Trk {
    std::vector<Ev> ev;
    void on(long long t, int ch, int p, int v) { ev.push_back({t, {static_cast<std::uint8_t>(0x90 | ch), static_cast<std::uint8_t>(p), static_cast<std::uint8_t>(v)}}); }
    void off(long long t, int ch, int p, int v = 0) { ev.push_back({t, {static_cast<std::uint8_t>(0x80 | ch), static_cast<std::uint8_t>(p), static_cast<std::uint8_t>(v)}}); }
    void note(long long t, long long d, int ch, int p, int v) { on(t, ch, p, v), off(t + d, ch, p); }
    void prog(long long t, int ch, int p) { ev.push_back({t, {static_cast<std::uint8_t>(0xC0 | ch), static_cast<std::uint8_t>(p)}}); }
    void cc(long long t, int ch, int c, int v) { ev.push_back({t, {static_cast<std::uint8_t>(0xB0 | ch), static_cast<std::uint8_t>(c), static_cast<std::uint8_t>(v)}}); }
    void meta(long long t, int type, std::vector<std::uint8_t> d) {
        std::vector<std::uint8_t> b = {0xFF, static_cast<std::uint8_t>(type), static_cast<std::uint8_t>(d.size())};
        b.insert(b.end(), d.begin(), d.end());
        ev.push_back({t, b});
    }
    void tempo(long long t, int us) { meta(t, 0x51, {static_cast<std::uint8_t>(us >> 16), static_cast<std::uint8_t>(us >> 8), static_cast<std::uint8_t>(us)}); }
    void sig(long long t, int n, int exp, int clocks = 24, int n32 = 8) {
        meta(t, 0x58, {static_cast<std::uint8_t>(n), static_cast<std::uint8_t>(exp), static_cast<std::uint8_t>(clocks), static_cast<std::uint8_t>(n32)});
    }
};

void vlq(std::vector<std::uint8_t>& o, unsigned long long v) {
    std::uint8_t b[10];
    int k = 0;
    b[k++] = static_cast<std::uint8_t>(v & 127);
    while ((v >>= 7) != 0) b[k++] = static_cast<std::uint8_t>((v & 127) | 128);
    while (k > 0) o.push_back(b[--k]);
}

std::vector<std::uint8_t> smf(int format, int ppq, const std::vector<Trk>& tracks) {
    std::vector<std::uint8_t> f = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, static_cast<std::uint8_t>(format), 0,
                                   static_cast<std::uint8_t>(tracks.size()), static_cast<std::uint8_t>(ppq >> 8),
                                   static_cast<std::uint8_t>(ppq & 255)};
    for (const auto& t : tracks) {
        auto ev = t.ev;
        std::stable_sort(ev.begin(), ev.end(), [](const Ev& a, const Ev& b) { return a.tick < b.tick; });
        std::vector<std::uint8_t> d;
        long long last = 0;
        for (const auto& e : ev) {
            vlq(d, static_cast<unsigned long long>(e.tick - last));
            d.insert(d.end(), e.bytes.begin(), e.bytes.end());
            last = e.tick;
        }
        vlq(d, 0);
        d.insert(d.end(), {0xFF, 0x2F, 0x00});
        f.insert(f.end(), {'M', 'T', 'r', 'k'});
        for (int s = 24; s >= 0; s -= 8) f.push_back(static_cast<std::uint8_t>(d.size() >> s));
        f.insert(f.end(), d.begin(), d.end());
    }
    return f;
}

// ---------------- this test's own reader ----------------
using NoteKey = std::tuple<long long, long long, int, int>;  // onset, duration, pitch, velocity
struct View {
    int ppq = 0;
    std::map<int, std::pair<std::optional<int>, std::vector<NoteKey>>> parts;  // channel -> (program, sorted notes)
    std::vector<std::tuple<long long, int, std::vector<std::uint8_t>>> map;    // sorted
};

View view(const std::vector<std::uint8_t>& bytes) {
    View v;
    auto f = midi::readSmf(bytes);
    if (!f) return v;
    v.ppq = f.value().division;
    std::vector<std::tuple<long long, int, std::size_t, int, int>> programs;  // tick, track, index, channel, program
    for (std::size_t ti = 0; ti < f.value().tracks.size(); ++ti) {
        std::map<std::pair<int, int>, std::deque<std::pair<long long, int>>> open;
        long long last = 0;
        const auto& es = f.value().tracks[ti].events;
        for (std::size_t i = 0; i < es.size(); ++i) {
            const auto& e = es[i];
            last = std::max<long long>(last, e.tick);
            if (e.isMeta()) {
                if (e.metaType == 0x51 || e.metaType == 0x58 || e.metaType == 0x59) v.map.emplace_back(e.tick, e.metaType, e.data);
                continue;
            }
            if (e.isSysEx()) continue;
            if (e.kind() == 0xC0) programs.emplace_back(e.tick, static_cast<int>(ti), i, e.channel(), e.data[0]);
            const bool on = e.kind() == 0x90 && e.data[1] > 0, off = e.kind() == 0x80 || (e.kind() == 0x90 && e.data[1] == 0);
            if (on) open[{e.channel(), e.data[0]}].push_back({e.tick, e.data[1]});
            if (off) {
                auto& q = open[{e.channel(), e.data[0]}];
                if (q.empty()) continue;
                v.parts[e.channel()].second.emplace_back(q.front().first, e.tick - q.front().first, e.data[0], q.front().second);
                q.pop_front();
            }
        }
        for (auto& [k, q] : open)
            for (auto& [t, vel] : q) v.parts[k.first].second.emplace_back(t, last - t, k.second, vel);
    }
    std::sort(programs.begin(), programs.end());
    for (auto& [ch, p] : v.parts) {
        std::sort(p.second.begin(), p.second.end());
        for (const auto& [t, tr, i, c, prog] : programs)
            if (c == ch && t <= std::get<0>(p.second.front())) p.first = prog;
    }
    std::sort(v.map.begin(), v.map.end());
    return v;
}

// Imports, exports and compares; returns the chart (empty on failure).
std::string roundTrip(const std::string& name, const std::vector<std::uint8_t>& bytes, Dialect d = Dialect::Funk) {
    ImportOptions o;
    o.dialect = d;
    const auto r = importMidi(bytes, o);
    check(r.ok(), name + ": imported (" + r.refusalCode + " " + r.refusalMessage + ")");
    if (!r.ok()) return {};
    const auto again = importMidi(bytes, o);
    check(again.chart == r.chart && again.report.dump() == r.report.dump(), name + ": byte-identical rerun");
    ExpandOptions eo;
    eo.credit = "MG Chart";
    auto c = compileChart(r.chart, d, eo);
    check(c.ok(), name + ": the chart builds");
    if (!c.ok()) return {};
    for (const auto& p : c.value().doc.problems) check(p.severity != Severity::Error, name + ": no reader error: " + p.text());
    const View a = view(bytes), b = view(c.value().smf);
    check(a.ppq == b.ppq, name + ": same PPQ");
    check(a.map == b.map, name + ": same tempo, metre and key map");
    check(a.parts == b.parts, name + ": same parts and notes");
    return r.chart;
}

bool hasLoss(const ImportResult& r, const std::string& code) {
    for (const auto& l : r.report["losses"].asArray())
        if (l["code"].asString() == code && l["count"].asInt() > 0) return true;
    return false;
}

void refused(const std::string& name, const std::vector<std::uint8_t>& bytes, const std::string& code, ImportOptions o = {}) {
    const auto r = importMidi(bytes, o);
    check(r.refusalCode == code, name + ": refused with " + code + " (got '" + r.refusalCode + "')");
    check(r.chart.empty(), name + ": no chart on a refusal");
    check(r.report["refusal"]["code"].asString() == code, name + ": the report names the code");
}

// The first fixture: format 1, PPQ 96, tempo and metre changes, drums, five programs, an overlap, a key signature.
std::vector<std::uint8_t> fixtureA() {
    const int q = 96;
    Trk c;
    c.tempo(0, 500000);
    c.sig(0, 4, 2);
    c.meta(0, 0x59, {0xFE, 0x01});  // 2 flats, minor
    c.tempo(8 * q, 428571);
    c.sig(12 * q, 3, 2);
    c.tempo(12 * q, 600000);
    Trk drums;
    for (int i = 0; i < 24; ++i) drums.note(i * q / 2, q / 4, 9, i % 2 ? 42 : 36, 60 + i);
    std::vector<Trk> out = {c, drums};
    for (int ch = 0; ch < 5; ++ch) {
        Trk t;
        t.prog(0, ch, 10 * ch + 3);
        for (int i = 0; i < 10; ++i) t.note(i * q + ch, q - 1, ch, 48 + ch * 5 + i % 3, 40 + 8 * i);
        out.push_back(t);
    }
    out[2].note(q / 2, 3 * q, 0, 48, 90);  // same pitch overlapping a note of the part
    return smf(1, q, out);
}

// MG-3728: per exported track name, the (channel, pitch, onset) of its notes.
std::map<std::string, std::vector<std::tuple<int, int, long long>>> notesByTrack(const std::vector<std::uint8_t>& bytes) {
    std::map<std::string, std::vector<std::tuple<int, int, long long>>> out;
    auto f = midi::readSmf(bytes);
    if (!f) return out;
    for (const auto& t : f.value().tracks) {
        std::string name;
        for (const auto& e : t.events)
            if (e.isMeta() && e.metaType == 0x03 && name.empty()) name.assign(e.data.begin(), e.data.end());
        for (const auto& e : t.events)
            if (!e.isMeta() && !e.isSysEx() && e.kind() == 0x90 && e.data.size() >= 2 && e.data[1] > 0)
                out[name].emplace_back(e.channel(), e.data[0], static_cast<long long>(e.tick));
    }
    return out;
}

std::vector<std::uint8_t> nameBytes(const std::string& s) { return {s.begin(), s.end()}; }

// The lane codes of the report part on a source track (and channel, 1-based), and its lane source.
std::pair<std::string, std::string> partLane(const ImportResult& r, int track, int channel) {
    for (const auto& p : r.report["parts"].asArray())
        if (p["track"].asInt() == track && p["channel"].asInt() == channel)
            return {p["lanes"].asArray().empty() ? std::string() : p["lanes"].asArray().front().asString(), p["lane_from"].asString()};
    return {};
}

std::int64_t diagCount(const ImportResult& r, const std::string& code) {
    for (const auto& d : r.report["diagnostics"].asArray())
        if (d["code"].asString() == code) return d["count"].asInt();
    return 0;
}

// MG-3729: the (name, start tick) of each FF06 marker in a file, in file order of track 0 then the others.
std::vector<std::pair<std::string, long long>> markersOf(const std::vector<std::uint8_t>& bytes) {
    std::vector<std::pair<std::string, long long>> out;
    auto f = midi::readSmf(bytes);
    if (!f) return out;
    for (const auto& t : f.value().tracks)
        for (const auto& e : t.events)
            if (e.isMeta() && e.metaType == 0x06) out.emplace_back(std::string(e.data.begin(), e.data.end()), static_cast<long long>(e.tick));
    return out;
}

std::vector<std::string> sectionLines(const std::string& chart) {
    std::vector<std::string> out;
    std::size_t at = 0;
    while ((at = chart.find("\nSECTION ", at)) != std::string::npos) {
        const auto end = chart.find('\n', at + 1);
        out.push_back(chart.substr(at + 1, end - at - 1));
        at = end;
    }
    return out;
}

bool hasProblem(const ImportResult& r, const std::string& code, bool loss) {
    for (const auto& d : r.report[loss ? "losses" : "diagnostics"].asArray())
        if (d["code"].asString() == code && d["count"].asInt() > 0) return true;
    return false;
}

}  // namespace

MG_TEST_MAIN(chart_import_check) {
    // ---- round trips ----
    const std::string chartA = roundTrip("format 1 PPQ 96", fixtureA());
    check(chartA.find("LANE KICK channel=10") != std::string::npos, "drums on a drum lane, channel 10");
    check(chartA.find("program=3") != std::string::npos, "a program kept on a LANE line");
    roundTrip("format 1 PPQ 96, industrial", fixtureA(), Dialect::Industrial);
    {  // format 0, PPQ 383, odd ticks, mid-bar tempo and metre, zero-length notes, 16 channels with programs
        Trk t;
        t.tempo(0, 512345);
        t.sig(0, 7, 3, 36, 8);
        t.tempo(1001, 333333);
        t.sig(1777, 5, 4, 12, 8);
        t.tempo(1777, 700001);
        t.tempo(1777, 650000);  // two at one tick: both kept, in order
        for (int ch = 0; ch < 16; ++ch) {
            t.prog(0, ch, (ch * 7) % 128);
            for (int i = 0; i < 6; ++i) t.note(13 + i * 211 + ch * 3, 97 + i, ch, 30 + ch * 4 + i, 1 + (ch * 8 + i) % 127);
        }
        t.on(500, 2, 100, 77);
        t.off(500, 2, 100);  // zero length
        roundTrip("format 0 PPQ 383", smf(0, 383, {t}));
    }
    {  // PPQ 960, no tempo and no time signature at all
        Trk t;
        for (int i = 0; i < 40; ++i) t.note(i * 241, 480 + i, 0, 60 + i % 12, 100);
        roundTrip("PPQ 960 without tempo or metre", smf(1, 960, {t}));
    }
    {  // PPQ 480 with notes held across bar lines and a song longer than 200 bars
        Trk t;
        t.tempo(0, 500000);
        for (int i = 0; i < 300; ++i) t.note(i * 1920 + 960, 1920, 1, 40 + i % 20, 80);
        t.note(0, 300 * 1920, 3, 30, 70);  // nothing else stops a cut: this one crosses 300 bars
        refused("a note across 300 bars", smf(1, 480, {t}), "chart.import.no_section_cut");
        Trk u;
        u.tempo(0, 500000);
        for (int i = 0; i < 300; i += 2) u.note(i * 1920 + 960, 1920, 1, 40 + i % 20, 80);  // each crosses one bar line
        const std::string ch = roundTrip("PPQ 480, 300 bars, notes across bar lines", smf(1, 480, {u}));
        check(ch.find("SECTION \"Part 2\"") != std::string::npos, "more than one section");
    }


    // ---- MG-3728: lanes by part (track name, then GM program / drum pitch, then order with a warning) ----
    {
        // AC-1: a trumpet track on channel 2 and a bass track on channel 8, named after the funk lanes (the bass name
        // abbreviated), plus named drum tracks all on channel 10.
        Trk c;
        c.tempo(0, 500000);
        c.sig(0, 4, 2);
        Trk tpt, bass, kick, snare, hats;
        tpt.meta(0, 0x03, nameBytes("17 Trumpet"));
        tpt.prog(0, 1, 33);  // a misleading program: the name decides
        for (int i = 0; i < 8; ++i) tpt.note(i * 480, 400, 1, 70 + i % 3, 90);
        bass.meta(0, 0x03, nameBytes("08 Electric bass"));
        bass.prog(0, 7, 56);
        for (int i = 0; i < 8; ++i) bass.note(i * 480, 400, 7, 36 + i % 5, 100);
        kick.meta(0, 0x03, nameBytes("01 Kick"));
        snare.meta(0, 0x03, nameBytes("02 snare and ghost notes"));
        hats.meta(0, 0x03, nameBytes("03 Hi-hat"));
        for (int i = 0; i < 8; ++i) {
            kick.note(i * 480, 60, 9, 36, 110);
            snare.note(i * 480 + 240, 60, 9, 38, 100);
            hats.note(i * 480 + 120, 60, 9, 42, 80);
        }
        const auto bytes = smf(1, 480, {c, tpt, bass, kick, snare, hats});
        const std::string chart = roundTrip("MG-3728 named tracks", bytes);
        const auto r = importMidi(bytes);
        check(partLane(r, 1, 2) == std::make_pair(std::string("TPT"), std::string("track_name")), "AC-1: trumpet track on TPT by name");
        check(partLane(r, 2, 8) == std::make_pair(std::string("BASS"), std::string("track_name")), "AC-1: bass track on BASS by name");
        check(partLane(r, 3, 10).first == "KICK" && partLane(r, 4, 10).first == "SNARE" && partLane(r, 5, 10).first == "HATS",
              "named drum tracks on KICK, SNARE and HATS");
        check(diagCount(r, "chart.import.lane_by_order") == 0 && diagCount(r, "chart.import.lane_by_program") == 0,
              "named tracks need no fallback");
        check(chart.find("LANE TPT channel=2 program=33") != std::string::npos, "the trumpet lane keeps channel 2 and its program");
        // AC-4: the export puts every lane back on its own track.
        auto c2 = compileChart(chart, Dialect::Funk, {});
        check(c2.ok(), "MG-3728: the chart builds");
        if (c2.ok()) {
            const auto tracks = notesByTrack(c2.value().smf);
            const auto has = [&](const std::string& name, int ch, int pitch) {
                if (!tracks.count(name)) return false;
                for (const auto& [c3, p, t] : tracks.at(name))
                    if (c3 != ch || (pitch >= 0 && p != pitch)) return false;
                return !tracks.at(name).empty();
            };
            check(has("17 Trumpet", 1, -1) && tracks.at("17 Trumpet").size() == 8, "AC-4: the trumpet notes are on track 17 Trumpet");
            // MG-3729: the abbreviated source name is kept as the bass lane's track name (LANE name=).
            check(has("08 Electric bass", 7, -1) && tracks.at("08 Electric bass").size() == 8, "AC-4: the bass notes are on the bass track");
            check(has("01 Kick", 9, 36) && has("02 snare and ghost notes", 9, 38)  /* MG-3729: the source spelling */ && has("03 Hi-hat", 9, 42),
                  "AC-4: each drum lane on its own track");
        }
    }
    {
        // AC-2 and research P8: unnamed tracks follow their GM program, with a diagnostic; an unnamed drum part
        // follows its most frequent pitch.
        Trk c;
        c.tempo(0, 500000);
        Trk tpt, bass;
        tpt.prog(0, 1, 56);
        for (int i = 0; i < 6; ++i) tpt.note(i * 480, 400, 1, 72, 90);
        bass.prog(0, 7, 33);
        for (int i = 0; i < 6; ++i) bass.note(i * 480, 400, 7, 40, 90);
        const auto bytes = smf(1, 480, {c, tpt, bass});
        roundTrip("MG-3728 programs", bytes);
        const auto r = importMidi(bytes);
        check(partLane(r, 1, 2) == std::make_pair(std::string("TPT"), std::string("program")), "AC-2: program 56 on TPT");
        check(partLane(r, 2, 8) == std::make_pair(std::string("BASS"), std::string("program")), "AC-2: program 33 on BASS");
        check(diagCount(r, "chart.import.lane_by_program") == 2, "P8: lane_by_program counts both parts");
        const auto ri = importMidi(bytes, ImportOptions{Dialect::Industrial});
        check(partLane(ri, 1, 2).first == "STAB" && partLane(ri, 2, 8).first == "BASS", "industrial program table");
        Trk d;
        for (int i = 0; i < 6; ++i) d.note(i * 240, 60, 9, 38, 90);
        d.note(30, 60, 9, 36, 90);
        const auto r2 = importMidi(smf(1, 480, {c, d}));
        check(partLane(r2, 1, 10) == std::make_pair(std::string("SNARE"), std::string("drum_pitch")), "unnamed drums by their most frequent pitch");
    }
    {
        // AC-3: neither a lane name nor a program: order, with the named warning.
        Trk c;
        c.tempo(0, 500000);
        Trk t;
        t.meta(0, 0x03, nameBytes("Lead Vox"));
        for (int i = 0; i < 4; ++i) t.note(i * 480, 400, 3, 64, 90);
        const auto bytes = smf(1, 480, {c, t});
        roundTrip("MG-3728 order", bytes);
        const auto r = importMidi(bytes);
        check(partLane(r, 1, 4).second == "order", "AC-3: lane by order");
        check(diagCount(r, "chart.import.lane_by_order") == 1, "AC-3: lane_by_order warning in the report");
        // A named lane is never taken by an earlier fallback; a duplicate name falls back.
        Trk a, b, n;
        a.prog(0, 0, 33);  // program says BASS, track comes first
        for (int i = 0; i < 4; ++i) a.note(i * 480, 400, 0, 40, 90);
        b.meta(0, 0x03, nameBytes("BASS"));
        for (int i = 0; i < 4; ++i) b.note(i * 480, 400, 1, 41, 90);
        n.meta(0, 0x03, nameBytes("bass"));
        for (int i = 0; i < 4; ++i) n.note(i * 480, 400, 2, 42, 90);
        const auto r3 = importMidi(smf(1, 480, {c, a, b, n}));
        check(partLane(r3, 2, 2).first == "BASS" && partLane(r3, 1, 1).second == "order" && partLane(r3, 3, 3).second == "order",
              "named BASS wins over the program; the duplicate name and the taken program fall back to order");
    }

    // ---- MG-3729: markers become sections, the title and track names are kept, no trailing empty bar ----
    {
        // AC-1: 3 markers on bar lines (4/4, PPQ 480) at bars 1, 3 and 6; 8 bars of notes.
        Trk c;
        c.meta(0, 0x03, nameBytes("Planted Title"));
        c.tempo(0, 500000);
        c.sig(0, 4, 2);
        c.meta(0, 0x06, nameBytes("Intro"));
        c.meta(2 * 1920, 0x06, nameBytes("Verse"));
        c.meta(5 * 1920, 0x06, nameBytes("Out"));
        c.meta(0, 0x01, nameBytes("a text event"));
        Trk t;
        t.meta(0, 0x03, nameBytes("Lead Vox"));
        for (int i = 0; i < 16; ++i) t.note(i * 960, 900, 0, 60 + i % 5, 90);
        Trk u;
        u.meta(0, 0x03, nameBytes("17 Trumpet"));
        for (int i = 0; i < 8; ++i) u.note(i * 1920, 480, 4, 70, 90);
        Trk empty;
        empty.meta(0, 0x03, nameBytes("Unused helper"));
        const auto bytes = smf(1, 480, {c, t, u, empty});
        const std::string chart = roundTrip("MG-3729 three markers", bytes);
        const auto r = importMidi(bytes);
        const auto secs = sectionLines(chart);
        check(secs.size() == 3 && secs[0].rfind("SECTION \"Intro\" bars=2 ", 0) == 0 && secs[1].rfind("SECTION \"Verse\" bars=3 ", 0) == 0 &&
                  secs[2].rfind("SECTION \"Out\" bars=3 ", 0) == 0,
              "AC-1: 3 SECTIONs at the marker bars (" + std::to_string(secs.size()) + ")");
        std::int64_t textDropped = 0;
        for (const auto& l : r.report["losses"].asArray())
            if (l["code"].asString() == "chart.import.text_dropped") textDropped = l["count"].asInt();
        check(textDropped == 1, "AC-1: markers are not text_dropped (only the one text event is)");
        check(chart.find("SONG \"Planted Title\"\n") != std::string::npos, "AC-2: SONG is the track-0 title");
        check(!hasProblem(r, "chart.import.no_title", false) && !hasProblem(r, "chart.import.no_markers", false), "no title or marker diagnostic");
        check(chart.find("name=\"Lead Vox\"") != std::string::npos && chart.find("name=\"17 Trumpet\"") == std::string::npos,
              "AC-3: a non-dialect name is written; a dialect name is not");
        check(hasProblem(r, "chart.import.track_names_dropped", true), "the note-less track's name is dropped");
        auto built = compileChart(chart, Dialect::Funk, {});
        check(built.ok(), "MG-3729 chart builds");
        if (built.ok()) {
            const auto tracks = notesByTrack(built.value().smf);
            check(tracks.count("Lead Vox") && tracks.at("Lead Vox").size() == 16 && tracks.count("17 Trumpet") && tracks.at("17 Trumpet").size() == 8,
                  "AC-3: track names round-trip with their notes");
            const auto ms = markersOf(built.value().smf);
            check(ms == std::vector<std::pair<std::string, long long>>{{"Intro", 0}, {"Verse", 3840}, {"Out", 9600}},
                  "the export writes the same markers at the same ticks");
            auto f = midi::readSmf(built.value().smf);
            std::string t0;
            for (const auto& e : f.value().tracks.front().events)
                if (e.isMeta() && e.metaType == 0x03 && t0.empty()) t0.assign(e.data.begin(), e.data.end());
            check(t0 == "Planted Title", "the export's track 0 name is the title");
        }
    }
    {
        // Research P9: 10 markers on bar lines import as 10 SECTIONs with the same names and start bars.
        const std::vector<std::string> names = {"Intro", "Pocket", "Vamp A", "Lift", "Vamp B", "Trio Stop", "Vamp C", "Lift 2", "Vamp D", "Coda"};
        const std::vector<int> at = {0, 2, 4, 5, 8, 10, 11, 13, 16, 18};
        Trk c;
        c.tempo(0, 500000);
        c.sig(0, 4, 2);
        for (std::size_t i = 0; i < names.size(); ++i) c.meta(at[i] * 1920LL, 0x06, nameBytes(names[i]));
        Trk t;
        for (int i = 0; i < 40; ++i) t.note(i * 960, 400, 1, 50 + i % 7, 80);
        const auto bytes = smf(1, 480, {c, t});
        const std::string chart = roundTrip("MG-3729 ten markers", bytes);
        const auto secs = sectionLines(chart);
        bool same = secs.size() == names.size();
        for (std::size_t i = 0; same && i < names.size(); ++i) {
            const int bars = (i + 1 < at.size() ? at[i + 1] : 20) - at[i];
            same = secs[i].rfind("SECTION \"" + names[i] + "\" bars=" + std::to_string(bars) + " ", 0) == 0;
        }
        check(same, "P9: 10 markers -> 10 SECTIONs with the same names and bars");
        auto built = compileChart(chart, Dialect::Funk, {});
        if (built.ok()) {
            const auto ms = markersOf(built.value().smf);
            bool back = ms.size() == names.size();
            for (std::size_t i = 0; back && i < names.size(); ++i) back = ms[i].first == names[i] && ms[i].second == at[i] * 1920LL;
            check(back, "P9: the export has the same 10 markers");
        }
    }
    {
        // Off-bar markers move to the nearest bar line and are reported; a marker on a bar line crossed by a note keeps
        // its bar (amendment 2026-12-19 (b)); a marker after the last note gets its own bar; no markers -> no_markers;
        // no title -> no_title.
        Trk c;
        c.tempo(0, 500000);
        c.sig(0, 4, 2);
        c.meta(1920 + 100, 0x06, nameBytes("Near two"));      // -> bar 2 (moved)
        c.meta(3 * 1920 - 50, 0x06, nameBytes("Near four"));  // -> bar 4 (moved), crossed by the long note: stays
        c.meta(6 * 1920, 0x06, nameBytes("Late"));            // after the last note's bar: its own bar 7
        Trk t;
        for (int i = 0; i < 12; ++i) t.note(i * 960, 400, 1, 50, 80);
        t.note(3 * 1920 - 240, 960, 2, 70, 80);  // across the bar 3/4 line
        const auto bytes = smf(1, 480, {c, t});
        const std::string chart = roundTrip("MG-3729 moved markers", bytes);
        const auto r = importMidi(bytes);
        const auto secs = sectionLines(chart);
        check(secs.size() == 4 && secs[0].rfind("SECTION \"Part 1\" bars=1 ", 0) == 0 && secs[1].rfind("SECTION \"Near two\" bars=2 ", 0) == 0 &&
                  secs[2].rfind("SECTION \"Near four\" bars=3 ", 0) == 0 && secs[3].rfind("SECTION \"Late\" bars=1 ", 0) == 0,
              "off-grid markers moved to the nearest bar line; a crossed bar line keeps its marker; leading bars are Part 1");
        int moved = 0, crossing = 0;
        for (const auto& d : r.report["diagnostics"].asArray()) {
            if (d["code"].asString() == "chart.import.marker_moved") moved = static_cast<int>(d["count"].asInt());
            if (d["code"].asString() == "chart.import.notes_cross_section") crossing = static_cast<int>(d["count"].asInt());
        }
        check(moved == 2 && crossing == 1 && !hasProblem(r, "chart.import.markers_merged", true) &&
                  !hasProblem(r, "chart.import.markers_dropped", true) && hasProblem(r, "chart.import.no_title", false),
              "marker_moved per moved marker, the crossing note counted, no marker dropped, no_title reported");
        Trk plain;
        for (int i = 0; i < 4; ++i) plain.note(i * 480, 400, 0, 60, 80);
        const auto r2 = importMidi(smf(1, 480, {plain}));
        check(hasProblem(r2, "chart.import.no_markers", false) && sectionLines(r2.chart).size() == 1, "no markers: one section and no_markers");
    }
    {
        // SC-006 (amendment 2026-12-19 (b)): the bass anticipates the downbeat at every section start; the 10 SECTIONs
        // still equal the 10 markers, every anticipation stays in the earlier section and is counted, note-exact.
        const std::vector<std::string> names = {"Intro", "Pocket", "Vamp A", "Lift", "Vamp B", "Trio Stop", "Vamp C", "Lift 2", "Vamp D", "Coda"};
        const std::vector<int> at = {0, 2, 4, 5, 8, 10, 11, 13, 16, 18};
        Trk c;
        c.tempo(0, 500000);
        c.sig(0, 4, 2);
        for (std::size_t i = 0; i < names.size(); ++i) c.meta(at[i] * 1920LL, 0x06, nameBytes(names[i]));
        Trk drums, bass;
        for (int i = 0; i < 40; ++i) drums.note(i * 960, 120, 9, 36 + 2 * (i % 2), 100);
        for (std::size_t i = 1; i < at.size(); ++i) {
            bass.note(at[i] * 1920LL - 240, 480, 1, 40 + static_cast<int>(i), 90);  // an eighth before the line, across it
            bass.note(at[i] * 1920LL + 480, 240, 1, 33 + static_cast<int>(i), 80);
        }
        bass.note(19 * 1920 + 960, 2400, 1, 45, 70);  // rings 480 ticks past the song end (inside the 4-quarter tail)
        const auto bytes = smf(1, 480, {c, drums, bass});
        const std::string chart = roundTrip("MG-3729 anticipations at every section start", bytes);
        const auto secs = sectionLines(chart);
        bool same = secs.size() == names.size();
        for (std::size_t i = 0; same && i < names.size(); ++i) {
            const int bars = (i + 1 < at.size() ? at[i + 1] : 20) - at[i];
            same = secs[i].rfind("SECTION \"" + names[i] + "\" bars=" + std::to_string(bars) + " ", 0) == 0;
        }
        check(same, "SC-006: 10 markers with anticipations -> 10 SECTIONs with the same names and start bars");
        const auto r = importMidi(bytes);
        int crossing = 0;
        for (const auto& d : r.report["diagnostics"].asArray())
            if (d["code"].asString() == "chart.import.notes_cross_section") crossing = static_cast<int>(d["count"].asInt());
        check(crossing == 9 && !hasProblem(r, "chart.import.marker_moved", false) && !hasProblem(r, "chart.import.markers_merged", true),
              "SC-006: the 9 anticipations are counted; no marker moved or merged (" + std::to_string(crossing) + ")");
        auto built = compileChart(chart, Dialect::Funk, {});
        if (built.ok()) {
            const auto ms = markersOf(built.value().smf);
            bool back = ms.size() == names.size();
            for (std::size_t i = 0; back && i < names.size(); ++i) back = ms[i].first == names[i] && ms[i].second == at[i] * 1920LL;
            check(back, "SC-006: the export has the same 10 markers at the same ticks");
        }
    }
    {
        // Two markers on one bar line: one section named after the first, one markers_merged loss.
        Trk c;
        c.tempo(0, 500000);
        c.meta(0, 0x06, nameBytes("A"));
        c.meta(1920, 0x06, nameBytes("B"));
        c.meta(1920, 0x06, nameBytes("B too"));
        Trk t;
        for (int i = 0; i < 8; ++i) t.note(i * 480, 400, 0, 60, 80);
        const auto bytes = smf(1, 480, {c, t});
        const auto secs = sectionLines(roundTrip("MG-3729 two markers on one bar", bytes));
        const auto r = importMidi(bytes);
        check(secs.size() == 2 && secs[1].rfind("SECTION \"B\" bars=1 ", 0) == 0 && hasProblem(r, "chart.import.markers_merged", true),
              "two markers on one bar: one section named after the first, markers_merged reported");
    }
    {
        // FR-012: in a MAP chart a TAKE note may ring into later sections, up to 4 x PPQ past the song end; no further.
        const auto mapChart = [](const std::string& lastTake) {
            return "CHART 3\nSONG \"M\"\nPPQ 480\nMETRE 4/4\nMAP exact\nMAP TEMPO 0 500000\nLANE BASS channel=2\n"
                   "SECTION \"a\" bars=1 metre=4/4\nTAKE BASS 0 2400 40 100\nSECTION \"b\" bars=1 metre=4/4\n" + lastTake + "\nEND OF SONG\n";
        };
        auto ok = compileChart(mapChart("TAKE BASS 0 3840 41 100"), Dialect::Funk, {});
        check(ok.ok(), "MAP chart: a TAKE note rings into the next section and to song end + 4 quarters" +
                           (ok.ok() ? std::string() : ": " + ok.error().message));
        auto bad = compileChart(mapChart("TAKE BASS 0 3841 41 100"), Dialect::Funk, {});
        check(!bad.ok(), "MAP chart: a TAKE note past the song end + 4 quarters is refused");
    }
    {
        // AC-4 and P11: the end of track lies 2 bars after the last note; the last note rings 1 tick past its bar line.
        Trk c;
        c.tempo(0, 500000);
        c.sig(0, 4, 2);
        c.sig(4 * 1920, 3, 2);  // a signature exactly on the last bar line adds no bar
        Trk t;
        for (int i = 0; i < 4; ++i) t.note(i * 1920, 480, 0, 60, 80);
        t.note(3 * 1920 + 960, 961, 0, 64, 80);  // ends at 4 * 1920 + 1
        t.meta(6 * 1920, 0x01, nameBytes("late text"));  // pushes the end of track to bar 7
        const auto bytes = smf(1, 480, {c, t});
        const std::string chart = roundTrip("MG-3729 end of track after the last note", bytes);
        const auto r = importMidi(bytes);
        check(r.report["bars"].asInt() == 4, "AC-4: bars equal the last onset's bar (" + std::to_string(r.report["bars"].asInt()) + ")");
        auto built = compileChart(chart, Dialect::Funk, {});
        bool remark = false;
        if (built.ok())
            for (const auto& p : built.value().doc.problems) remark = remark || p.text().find("no notes start in bar") != std::string::npos;
        check(built.ok() && !remark, "AC-4: the export has no empty-bar remark");
        // A hand-written chart (no MAP lines) still refuses a TAKE note past its section.
        auto hand = compileChart("CHART 3\nSONG \"L\"\nSECTION \"a\" bars=1\nTAKE BASS 0 1921 40 100\nEND OF SONG\n", Dialect::Funk, {});
        check(!hand.ok(), "without MAP lines a TAKE note may not end after its section");
    }
    {
        // LANE name= reader rules.
        const std::string head = "CHART 3\nSONG \"L\"\n";
        const std::string tail = "SECTION \"a\" bars=1\nTAKE BASS 0 480 40 100\nEND OF SONG\n";
        auto named = compileChart(head + "LANE BASS channel=3 program=33 name=\"My Bass 2\"\n" + tail, Dialect::Funk, {});
        check(named.ok() && notesByTrack(named.value().smf).count("My Bass 2"), "LANE name= names the exported track");
        const auto refusedLine = [](const std::string& text, int line, const std::string& what) {
            const auto doc = readChart(text, Dialect::Funk);
            bool found = false;
            for (const auto& p : doc.problems) found = found || (p.severity == Severity::Error && p.span.line == line);
            check(found, "refused line: " + what);
        };
        refusedLine(head + "LANE BASS channel=3 name=\"x\n" + tail, 3, "LANE name= without a closing quote");
        refusedLine(head + "LANE BASS channel=3 name=\"\"\n" + tail, 3, "LANE name= empty");
        refusedLine(head + "LANE BASS name=\"x\" channel=3\n" + tail, 3, "LANE name= not last");
        refusedLine(head + "LANE BASS channel=3 name=\"" + std::string(201, 'a') + "\"\n" + tail, 3, "LANE name= over 200 bytes");
        auto plain = compileChart(head + "LANE BASS channel=3\n" + tail, Dialect::Funk, {});
        auto plain2 = compileChart(head + "LANE BASS channel=3\n" + tail, Dialect::Funk, {});
        check(plain.ok() && plain2.ok() && plain.value().smf == plain2.value().smf && notesByTrack(plain.value().smf).count("08 Electric bass, finger and slap"),
              "without name= the dialect track name stays");
    }
    // ---- report-only codes ----
    {
        Trk t;
        t.meta(0, 0x03, {'P', 'n', 'o'});
        t.meta(0, 0x03, {'P', '2'});  // MG-3729: a track's second name is dropped (its first is the title)
        t.meta(0, 0x05, {'l', 'a'});
        t.ev.push_back({0, {0xF0, 0x03, 0x7E, 0x00, 0xF7}});
        t.meta(0, 0x21, {0x00});
        t.prog(0, 0, 5);
        t.note(10, 100, 0, 60, 90);
        t.prog(200, 0, 9);  // after the first note
        t.cc(20, 0, 7, 100);
        t.ev.push_back({30, {0xE0, 0x00, 0x50}});
        t.ev.push_back({40, {0xD0, 0x40}});
        t.on(300, 0, 62, 90);
        t.off(400, 0, 62, 90);  // release velocity 90
        t.off(450, 0, 70);      // no open note
        t.on(500, 0, 64, 80);   // never ended
        const auto r = importMidi(smf(1, 480, {t}));
        check(r.ok(), "losses: imported");
        for (const char* code : {"chart.import.track_names_dropped", "chart.import.text_dropped", "chart.import.sysex_dropped",
                                 "chart.import.meta_dropped", "chart.import.program_change_dropped", "chart.import.controllers_dropped",
                                 "chart.import.pitch_bend_dropped", "chart.import.aftertouch_dropped", "chart.import.release_velocity_dropped",
                                 "chart.import.unmatched_note_off", "chart.import.unterminated_note"})
            check(hasLoss(r, code), std::string("losses: ") + code);
    }

    // ---- refusals, one per code ----
    refused("not MIDI", std::vector<std::uint8_t>{'n', 'o', 't', ' ', 'm', 'i', 'd', 'i'}, "chart.import.parse_failed");
    {
        Trk t;
        t.tempo(0, 500000);
        refused("no notes", smf(1, 480, {t}), "chart.import.no_notes");
    }
    {
        Trk t;
        for (int i = 0; i < 28; ++i) t.note(i, 1000, 0, 60, 90);  // 28 same-pitch overlaps need 28 lanes
        refused("too many lanes", smf(1, 480, {t}), "chart.import.too_many_lanes");
    }
    {
        ImportOptions o;
        o.maxChartBytes = 100;
        refused("too large", fixtureA(), "chart.import.too_large", o);
    }
    {
        ImportOptions o;
        o.editChart = [](std::string& text) {
            const auto at = text.find("TAKE KICK ");
            if (at != std::string::npos) text.insert(at + 10, "0 5 36 100 ");
        };
        refused("round trip mismatch (planted)", fixtureA(), "chart.import.roundtrip_mismatch", o);
    }

    // ---- the CHART 3 header lines ----
    {
        const std::string base = "CHART 3\nSONG \"L\"\nLANE BASS channel=3 program=33\nSECTION \"a\" bars=1\nTAKE BASS 0 480 40 100\nEND OF SONG\n";
        auto c = compileChart(base, Dialect::Funk, {});
        check(c.ok() && !c.value().smf.empty(), "LANE: builds");
        if (c.ok()) {
            const View v = view(c.value().smf);
            check(v.parts.count(2) && v.parts.at(2).first == 33, "LANE: channel 3 with program 33");
        }
        const auto refusedLine = [](const std::string& text, int line, const std::string& what) {
            const auto doc = readChart(text, Dialect::Funk);
            bool found = false;
            for (const auto& p : doc.problems) found = found || (p.severity == Severity::Error && p.span.line == line);
            check(found, "refused line: " + what);
        };
        const std::string head = "CHART 3\nSONG \"L\"\n";
        const std::string tail = "SECTION \"a\" bars=1\nTAKE BASS 0 480 40 100\nEND OF SONG\n";
        refusedLine(head + "LANE KIT channel=3\n" + tail, 3, "LANE unknown lane");
        refusedLine(head + "LANE BASS channel=3\nLANE BASS channel=4\n" + tail, 4, "LANE twice");
        refusedLine(head + "LANE BASS channel=17\n" + tail, 3, "LANE channel 17");
        refusedLine(head + "LANE BASS channel=2 program=128\n" + tail, 3, "LANE program 128");
        refusedLine(head + "LANE BASS program=1\n" + tail, 3, "LANE without channel");
        refusedLine("CHART 2\nSONG \"L\"\nLANE BASS channel=3\n" + tail, 3, "LANE before CHART 3");
        refusedLine(head + tail.substr(0, tail.size() - 12) + "LANE BASS channel=3\nEND OF SONG\n", 5, "LANE inside a section");
        refusedLine(head + "PPQ 96\nPPQ 96\n" + tail, 4, "a second PPQ");
        refusedLine(head + "PPQ 0\n" + tail, 3, "PPQ 0");
        refusedLine(head + "PPQ 96\nPAT b BASS\n" + tail, 4, "PAT under PPQ 96");
        refusedLine(head + "MAP TEMPO 10 500000\nMAP TEMPO 5 500000\n" + tail, 4, "MAP out of order");
        refusedLine(head + "MAP METRE 0 3/5 24 8\n" + tail, 3, "MAP denominator not a power of two");
        refusedLine(head + "MAP exact\nSECTION \"a\" bars=1\nTEMPO 1 120\nTAKE BASS 0 480 40 100\nEND OF SONG\n", 5,
                    "section TEMPO in a MAP chart");
        auto late = compileChart(head + "MAP TEMPO 999999 500000\n" + tail, Dialect::Funk, {});
        check(!late.ok(), "MAP event after the song's end stops the build");
        // Charts without the new lines: the same bytes as before (the archival fixtures and their hashes are guarded by
        // core.chart_lossless and the chart golden tests); here, a TAKE chart without LANE keeps the dialect channel
        // and writes no program change.
        auto plain = compileChart(head + tail, Dialect::Funk, {});
        check(plain.ok() && view(plain.value().smf).parts.count(7) && !view(plain.value().smf).parts.at(7).first.has_value(),
              "no LANE: dialect channel, no program change");
    }

    // ---- MCP tool chart.import_midi: the same chart and report as the core (and so as the CLI); its refusals ----
    {
        const auto reg = mg::mcp::builtinRegistry();
        auto call = [&](const mg::Json& args) {
            mg::mcp::ToolContext ctx;
            auto o = reg.call("chart.import_midi", args, ctx);
            check(o.has_value(), "chart.import_midi is registered");
            return o ? *o : mg::mcp::ToolOutcome{};
        };
        auto b64 = [](const std::vector<std::uint8_t>& in) {
            static const char* k = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
            std::string s;
            for (std::size_t i = 0; i < in.size(); i += 3) {
                const std::uint32_t n = (std::uint32_t(in[i]) << 16) | (i + 1 < in.size() ? std::uint32_t(in[i + 1]) << 8 : 0u) |
                                        (i + 2 < in.size() ? std::uint32_t(in[i + 2]) : 0u);
                s += k[(n >> 18) & 63];
                s += k[(n >> 12) & 63];
                s += i + 1 < in.size() ? k[(n >> 6) & 63] : '=';
                s += i + 2 < in.size() ? k[n & 63] : '=';
            }
            return s;
        };
        auto code = [](const mg::mcp::ToolOutcome& o) {
            const std::string m = o.text.substr(0, o.text.find('\n'));
            return m.substr(0, m.find(':'));
        };
        for (const Dialect d : {Dialect::Funk, Dialect::Industrial}) {
            ImportOptions opt;
            opt.dialect = d;
            const auto core = importMidi(fixtureA(), opt);
            mg::JsonObject args{{"midi_base64", b64(fixtureA())}};
            if (d == Dialect::Industrial) args["dialect"] = std::string("industrial");
            const auto o = call(args);
            check(!o.isError, "MCP import succeeds (" + o.text + ")");
            check(!o.isError && o.structured["chart"].asString() == core.chart, "MCP chart equals the core chart");
            check(!o.isError && o.structured["report"].dump() == core.report.dump(), "MCP report equals the core report");
            check(!o.isError && o.structured["chart_sha256"].asString() == core.report["chart_sha256"].asString(),
                  "MCP chart_sha256 equals the report's");
        }
        check(code(call(mg::JsonObject{{"midi_base64", std::string("AA*A")}})) == "chart.import.base64", "MCP bad base64");
        check(code(call(mg::JsonObject{{"midi_base64", std::string("AAAAA")}})) == "chart.import.base64", "MCP base64 length");
        const auto dl = call(mg::JsonObject{{"midi_base64", b64(fixtureA())}, {"dialect", std::string("polka")}});
        check(dl.isError, "MCP unknown dialect refused");
        check(code(call(mg::JsonObject{{"midi_base64", b64({'n', 'o', 't', 'M'})}})) == "chart.import.parse_failed",
              "MCP refusal code matches the core's");
        {  // over the tool's 1 MiB chart limit: 4096 notes per lane across many lanes and bars
            Trk t;
            t.tempo(0, 500000);
            for (int i = 0; i < 72000; ++i) t.note(i * 7, 5, i % 16 == 9 ? 0 : i % 16, 24 + (i * 5) % 96, 1 + i % 127);
            const auto big = smf(1, 480, {t});
            const std::string enc = b64(big);
            check(enc.size() <= 1048576u, "large fixture fits the tool input (" + std::to_string(enc.size()) + " chars)");
            const auto core = importMidi(big);
            check(core.ok() && core.chart.size() > 1024u * 1024u, "large fixture is over 1 MiB of chart (" +
                  std::to_string(core.chart.size()) + " bytes)");
            check(code(call(mg::JsonObject{{"midi_base64", enc}})) == "chart.import.too_large", "MCP 1 MiB chart limit");
        }
    }

    // ---- 10,000 notes under 5 seconds ----
    {
        Trk t;
        t.tempo(0, 500000);
        for (int i = 0; i < 10000; ++i) t.note(i * 120, 100, i % 16 == 9 ? 0 : i % 16, 36 + i % 48, 1 + i % 127);
        const auto bytes = smf(1, 480, {t});
        const auto t0 = std::chrono::steady_clock::now();
        const auto r = importMidi(bytes);
        const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        check(r.ok(), "10,000 notes: imported");
        check(s < 5.0, "10,000 notes in under 5 s (took " + std::to_string(s) + " s)");
    }

    if (gFail) return 1;
    std::printf("chart_import_check: OK\n");
    return 0;
}
