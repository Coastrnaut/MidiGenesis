// MG-1156 (FR-007, User Story 4): the RP-218 host-comparison fixtures F01-F12 (protocol table in
// docs/lab/research-review-audit/after-t6/rp-218-reaper-comparisons.md on research/paper), written from hand-built
// Standard MIDI File bytes so F07, F08, F10 and F11 can hold what the product writer never writes, and each checked for
// its defining property with the independent SMF reader of the file-format oracles (oracle family: no product code).
//
//   mg_oracle_rp218_fixtures OUT_DIR    writes F01.mid .. F12.mid and fixtures.tsv (id, property, sha256); prints
//                                       "rp218_fixtures: OK (12 of 12 written)" when every property holds, else exits 1.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "../oracles/fileformat/sha256.h"
#include "../oracles/fileformat/smf.h"

namespace {

constexpr int kPpq = 480;
constexpr std::int64_t kBar = 4 * kPpq;

struct Ev {
    std::int64_t tick;
    std::string bytes;  // status byte included
};

struct Track {
    std::vector<Ev> evs;
    bool running = false;  // write consecutive channel events with the same status as running status
    void meta(std::int64_t t, int type, const std::string& data) {
        std::string b{static_cast<char>(0xFF), static_cast<char>(type), static_cast<char>(data.size())};
        evs.push_back({t, b + data});
    }
    void name(const std::string& n) { meta(0, 0x03, n); }
    void tempo(std::int64_t t, int bpm) {
        const int us = static_cast<int>(60000000LL / bpm);
        meta(t, 0x51, std::string{static_cast<char>(us >> 16), static_cast<char>((us >> 8) & 0xff), static_cast<char>(us & 0xff)});
    }
    void meter(std::int64_t t, int num, int denPow) {
        meta(t, 0x58, std::string{static_cast<char>(num), static_cast<char>(denPow), 24, 8});
    }
    void note(std::int64_t on, std::int64_t off, int key, int vel, int ch = 0) {
        evs.push_back({on, std::string{static_cast<char>(0x90 | ch), static_cast<char>(key), static_cast<char>(vel)}});
        evs.push_back({off, std::string{static_cast<char>(0x80 | ch), static_cast<char>(key), 0}});
    }
};

std::string vlq(std::int64_t v) {
    std::string out(1, static_cast<char>(v & 0x7f));
    while (v >>= 7) out.insert(out.begin(), static_cast<char>(0x80 | (v & 0x7f)));
    return out;
}

std::string be(std::uint32_t v, int n) {
    std::string s;
    for (int i = n - 1; i >= 0; --i) s.push_back(static_cast<char>((v >> (8 * i)) & 0xff));
    return s;
}

std::string chunk(const Track& t) {
    // Stable order by tick; events at one tick keep their insertion order (F08 on before off, F09 tempo before meter).
    std::vector<std::size_t> idx(t.evs.size());
    for (std::size_t i = 0; i < idx.size(); ++i) idx[i] = i;
    std::stable_sort(idx.begin(), idx.end(), [&](std::size_t a, std::size_t b) { return t.evs[a].tick < t.evs[b].tick; });
    std::string body;
    std::int64_t last = 0;
    int status = -1;
    for (std::size_t i : idx) {
        const Ev& e = t.evs[i];
        body += vlq(e.tick - last);
        last = e.tick;
        const int st = static_cast<unsigned char>(e.bytes[0]);
        if (t.running && st < 0xF0 && st == status) body += e.bytes.substr(1);
        else body += e.bytes;
        status = st < 0xF0 ? st : -1;
    }
    body += vlq(0) + std::string{static_cast<char>(0xFF), 0x2F, 0};
    return "MTrk" + be(static_cast<std::uint32_t>(body.size()), 4) + body;
}

std::string smf(int format, const std::vector<Track>& tracks) {
    std::string s = "MThd" + be(6, 4) + be(static_cast<std::uint32_t>(format), 2) + be(static_cast<std::uint32_t>(tracks.size()), 2) + be(kPpq, 2);
    for (const auto& t : tracks) s += chunk(t);
    return s;
}

Track conductor(int bpm = 120) {
    Track c;
    c.tempo(0, bpm);
    c.meter(0, 4, 2);
    return c;
}

Track scale(int bars, int ch = 0, int base = 60) {
    Track t;
    for (std::int64_t q = 0; q < bars * 4; ++q) t.note(q * kPpq, q * kPpq + kPpq / 2, base + static_cast<int>(q % 12), 90, ch);
    return t;
}

struct Fixture {
    std::string id, property, bytes;
    std::function<bool(const oracle::SmfFile&)> check;
};

std::vector<Fixture> fixtures() {
    using oracle::EvKind;
    std::vector<Fixture> f;
    {  // F01 single track, constant tempo
        Track t = conductor();
        for (const auto& e : scale(8).evs) t.evs.push_back(e);
        f.push_back({"F01", "single track, constant tempo: one track, 120 bpm, 4/4, 8 bars of quarter notes", smf(0, {t}),
                     [](const oracle::SmfFile& s) {
                         return s.format == 0 && s.tracks.size() == 1 && oracle::noteSpans(s.tracks[0]).size() == 32 &&
                                oracle::tempoList(s.tracks[0]).size() == 1 && oracle::tempoList(s.tracks[0])[0].second == 500000;
                     }});
    }
    {  // F02 multitrack
        f.push_back({"F02", "multitrack: drums on channel 10, bass, chords, melody, 4/4, 16 bars",
                     smf(1, {conductor(), scale(16, 9, 36), scale(16, 1, 40), scale(16, 2, 60), scale(16, 3, 72)}),
                     [](const oracle::SmfFile& s) {
                         return s.tracks.size() == 5 && s.tracks[1][0].ch == 9 && oracle::noteSpans(s.tracks[4]).size() == 64;
                     }});
    }
    {  // F03 tempo changes
        Track c;
        c.meter(0, 4, 2);
        c.tempo(0, 90);
        c.tempo(4 * kBar, 140);
        c.tempo(8 * kBar, 72);
        f.push_back({"F03", "tempo changes: 90, 140, 72 bpm at bar starts, 4/4, 12 bars", smf(1, {c, scale(12)}),
                     [](const oracle::SmfFile& s) {
                         const auto t = oracle::tempoList(s.tracks[0]);
                         return t.size() == 3 && t[0].second == 666666 && t[1] == std::make_pair(4 * kBar, std::int64_t(428571)) &&
                                t[2] == std::make_pair(8 * kBar, std::int64_t(833333));
                     }});
    }
    {  // F04 meter changes: 4 bars each of 4/4, 3/4, 7/8
        Track c;
        c.tempo(0, 120);
        c.meter(0, 4, 2);
        c.meter(4 * kBar, 3, 2);
        const std::int64_t b8 = 4 * kBar + 4 * 3 * kPpq;
        c.meter(b8, 7, 3);
        Track n;
        for (std::int64_t t = 0; t < b8 + 4 * 7 * kPpq / 2; t += kPpq / 2) n.note(t, t + kPpq / 4, 60, 80);
        f.push_back({"F04", "meter changes: 4/4 to 3/4 to 7/8 at bar starts, 12 bars", smf(1, {c, n}),
                     [b8](const oracle::SmfFile& s) {
                         const auto m = oracle::meterList(s.tracks[0]);
                         return m.size() == 3 && m[1] == std::make_tuple(4 * kBar, 3, 4) && m[2] == std::make_tuple(b8, 7, 8) &&
                                oracle::barToTick(12, m, kPpq) == b8 + 4 * 7 * kPpq / 2;
                     }});
    }
    {  // F05 velocity and duration range
        Track n;
        n.note(0, 1, 60, 1);
        n.note(kBar, kBar + kPpq, 62, 64);
        n.note(2 * kBar, 6 * kBar, 64, 127);
        f.push_back({"F05", "velocity and duration range: velocities 1, 64, 127; durations 1 tick to 4 bars", smf(1, {conductor(), n}),
                     [](const oracle::SmfFile& s) {
                         const auto sp = oracle::noteSpans(s.tracks[1]);
                         return sp.size() == 3 && std::get<3>(sp[0]) == 1 && std::get<1>(sp[0]) - std::get<0>(sp[0]) == 1 &&
                                std::get<3>(sp[2]) == 127 && std::get<1>(sp[2]) - std::get<0>(sp[2]) == 4 * kBar;
                     }});
    }
    {  // F06 track names
        Track a = scale(2), b = scale(2, 1), c = scale(2, 2);
        a.name("Lead Guitar");
        b.name("B\xC3\xA4sse und Str\xC3\xB6me");
        c.name("");
        f.push_back({"F06", "track names: spaces, non-ASCII letters, one empty name", smf(1, {conductor(), a, b, c}),
                     [](const oracle::SmfFile& s) {
                         auto nameOf = [&](std::size_t i) {
                             for (const auto& e : s.tracks[i])
                                 if (e.kind == EvKind::Meta && e.type == 0x03) return e.data;
                             return std::string("<none>");
                         };
                         return nameOf(1) == "Lead Guitar" && nameOf(2) == "B\xC3\xA4sse und Str\xC3\xB6me" && nameOf(3).empty();
                     }});
    }
    {  // F07 overlapping same pitch
        Track n;
        n.evs.push_back({0, "\x90\x3c\x50"});
        n.evs.push_back({240, "\x90\x3c\x50"});
        n.evs.push_back({480, std::string("\x80\x3c\x00", 3)});
        n.evs.push_back({720, std::string("\x80\x3c\x00", 3)});
        f.push_back({"F07", "overlapping same pitch: two notes of key 60, channel 1, overlapping on one track", smf(1, {conductor(), n}),
                     [](const oracle::SmfFile& s) {
                         int open = 0, most = 0;
                         for (const auto& e : s.tracks[1]) {
                             if (e.kind == EvKind::NoteOn && e.key == 60) most = std::max(most, ++open);
                             if (e.kind == EvKind::NoteOff && e.key == 60) --open;
                         }
                         return most == 2;
                     }});
    }
    {  // F08 zero-length note
        Track n = scale(1);
        n.note(kBar, kBar, 67, 90);
        f.push_back({"F08", "zero-length note: note-on and note-off at the same tick", smf(1, {conductor(), n}),
                     [](const oracle::SmfFile& s) {
                         for (const auto& sp : oracle::noteSpans(s.tracks[1]))
                             if (std::get<0>(sp) == std::get<1>(sp) && std::get<2>(sp) == 67) return true;
                         return false;
                     }});
    }
    {  // F09 tempo and meter at one tick
        Track c = conductor();
        c.tempo(4 * kBar, 100);
        c.meter(4 * kBar, 3, 2);
        f.push_back({"F09", "tempo and meter at one tick: both change at bar 5", smf(1, {c, scale(8)}),
                     [](const oracle::SmfFile& s) {
                         const auto t = oracle::tempoList(s.tracks[0]);
                         const auto m = oracle::meterList(s.tracks[0]);
                         return t.size() == 2 && m.size() == 2 && t[1].first == 4 * kBar && std::get<0>(m[1]) == 4 * kBar;
                     }});
    }
    {  // F10 events after end: a marker "end" at bar 4, one note ending a beat later
        Track c = conductor();
        c.meta(4 * kBar, 0x06, "end");
        Track n = scale(3);
        n.note(3 * kBar + 3 * kPpq, 4 * kBar + kPpq, 72, 90);
        f.push_back({"F10", "events after end: a note ends one beat after the declared end marker at bar 5", smf(1, {c, n}),
                     [](const oracle::SmfFile& s) {
                         std::int64_t end = -1, last = 0;
                         for (const auto& e : s.tracks[0])
                             if (e.kind == EvKind::Meta && e.type == 0x06 && e.data == "end") end = e.tick;
                         for (const auto& sp : oracle::noteSpans(s.tracks[1])) last = std::max(last, std::get<1>(sp));
                         return end == 4 * kBar && last > end;
                     }});
    }
    {  // F11 running status
        Track n;
        n.running = true;
        for (int i = 0; i < 8; ++i) n.evs.push_back({i * kPpq, std::string{static_cast<char>(0x90), static_cast<char>(60 + i), 90}});
        for (int i = 0; i < 8; ++i) n.evs.push_back({i * kPpq + kPpq / 2, std::string{static_cast<char>(0x90), static_cast<char>(60 + i), 0}});
        f.push_back({"F11", "running status: consecutive note events share one status byte (note-off as velocity 0)",
                     smf(1, {conductor(), n}), [](const oracle::SmfFile& s) {
                         int statusBytes = 0;
                         for (unsigned char b : s.chunks[1]) statusBytes += b == 0x90;
                         return oracle::noteSpans(s.tracks[1]).size() == 8 && statusBytes == 1;
                     }});
    }
    {  // F12 long file: 64 tracks, constant tempo
        std::vector<Track> ts{conductor()};
        for (int i = 1; i < 64; ++i) ts.push_back(scale(4, i % 16 == 9 ? 0 : i % 16, 36 + i % 48));
        f.push_back({"F12", "long file: 64 tracks, constant tempo", smf(1, ts), [](const oracle::SmfFile& s) {
                         return s.tracks.size() == 64 && oracle::tempoList(s.tracks[0]).size() == 1;
                     }});
    }
    return f;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::printf("usage: mg_oracle_rp218_fixtures OUT_DIR\n");
        return 2;
    }
    const std::filesystem::path out(argv[1]);  // ASCII build-tree path (CTest)
    std::filesystem::create_directories(out);
    std::ofstream tsv(out / "fixtures.tsv", std::ios::binary);
    tsv << "id\tproperty\tsha256\n";
    int ok = 0, written = 0;
    for (const auto& fx : fixtures()) {
        std::ofstream(out / (fx.id + ".mid"), std::ios::binary) << fx.bytes;
        ++written;
        const std::string sha = oracle::sha256Hex(fx.bytes);
        tsv << fx.id << '\t' << fx.property << '\t' << sha << '\n';
        bool good = false;
        try {
            good = fx.check(oracle::parseSmf(oracle::readFileBytes((out / (fx.id + ".mid")).string())));
        } catch (const std::exception& e) {
            std::printf("rp218_fixtures: %s unreadable: %s\n", fx.id.c_str(), e.what());
        }
        std::printf("rp218_fixtures: %s %s %s\n", fx.id.c_str(), good ? "ok" : "FAIL", sha.c_str());
        ok += good;
    }
    if (ok != 12 || written != 12) return 1;
    std::printf("rp218_fixtures: OK (12 of 12 written)\n");
    return 0;
}
