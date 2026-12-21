// MG-2134: second implementation of Q3-Q8. Its own MIDI reader and its own note pairing; it must not include
// fileformat/ or use anything of first.cpp (checked by the test).
#include <algorithm>
#include <cmath>
#include <cstdint>

#include "q18.h"

namespace q18 {

namespace {

using Num = std::int64_t;

struct Bad { std::string why; };

struct Raw { Num tick; int status; int a; int b; std::string text; };  // status 0xFF: a = meta type; 0xF0/0xF7: SysEx

class Cursor {
public:
    Cursor(const std::string& s, std::size_t from, std::size_t to) : s_(s), p_(from), end_(to) {}
    bool done() const { return p_ == end_; }
    int peek() const { return p_ < end_ ? static_cast<unsigned char>(s_[p_]) : throw Bad{"cut off"}; }
    int byte() { const int v = peek(); ++p_; return v; }
    int data() { const int v = byte(); return v < 128 ? v : throw Bad{"data byte above 127"}; }
    Num big(int n) { Num v = 0; while (n-- > 0) v = v * 256 + byte(); return v; }
    Num length() {  // one to four groups of 7 bits
        Num v = 0;
        for (int i = 0; i < 4; ++i) {
            const int c = byte();
            v = v * 128 + c % 128;
            if (c < 128) return v;
        }
        throw Bad{"length of more than four bytes"};
    }
    std::string take(Num n) {
        if (n < 0 || static_cast<std::size_t>(n) > end_ - p_) throw Bad{"cut off"};
        p_ += static_cast<std::size_t>(n);
        return s_.substr(p_ - static_cast<std::size_t>(n), static_cast<std::size_t>(n));
    }
private:
    const std::string& s_;
    std::size_t p_, end_;
};

std::vector<Raw> readTrack(const std::string& body) {
    Cursor c(body, 0, body.size());
    std::vector<Raw> out;
    Num tick = 0;
    int running = 0;
    for (;;) {
        tick += c.length();
        int status = c.peek();
        if (status >= 128) c.byte();
        else if (running) status = running;
        else throw Bad{"data without a status"};
        if (status == 0xFF) {
            const int type = c.byte();
            out.push_back({tick, status, type, 0, c.take(c.length())});
            running = 0;
            if (type != 0x2F) continue;
            if (!c.done()) throw Bad{"something after the end of the track"};
            return out;
        }
        if (status == 0xF0 || status == 0xF7) {
            out.push_back({tick, status, 0, 0, c.take(c.length())});
            running = 0;
            continue;
        }
        if (status > 0xEF) throw Bad{"status not allowed in a file"};
        running = status;
        const int a = c.data();
        const int family = status / 16;
        out.push_back({tick, status, a, family == 0xC || family == 0xD ? 0 : c.data(), {}});
    }
}

struct Song { Num format = 0, ppq = 0; std::vector<std::vector<Raw>> tracks; };

Song readSong(const std::string& midi) {
    Cursor c(midi, 0, midi.size());
    if (c.take(4) != "MThd") throw Bad{"no header"};
    const std::string head = c.take(c.big(4));
    if (head.size() < 6) throw Bad{"short header"};
    Cursor h(head, 0, head.size());
    Song s;
    s.format = h.big(2);
    const Num count = h.big(2);
    s.ppq = h.big(2);
    if (s.format > 2) throw Bad{"unknown format"};
    if (s.ppq >= 32768) throw Bad{"SMPTE division"};
    if (s.ppq == 0) throw Bad{"no ticks per quarter"};
    while (!c.done()) {
        const std::string id = c.take(4), body = c.take(c.big(4));
        if (id == "MTrk") s.tracks.push_back(readTrack(body));
    }
    if (static_cast<Num>(s.tracks.size()) != count) throw Bad{"wrong track count"};
    return s;
}

struct Point { Num tick; std::size_t place; };                    // place: position in the track
struct Line { std::vector<Point> starts, ends; };  // one pitch on one channel of one track

}  // namespace

void judgeSecond(const std::string& midi, const Table& table, Answer& out) {
    Song s;
    try {
        s = readSong(midi);
    } catch (const Bad& b) {
        for (int row = 3; row <= 8; ++row) out.fail(row, "unreadable: " + b.why);
        out.reports.push_back("Q3 unreadable: " + b.why);
        return;
    }
    const Num quarter = s.ppq, whole = 128 * quarter;
    if (s.format != 1) out.fail(3, "not format 1");

    // Q3 and Q6: the accepted meta events are 1, 2, 3, 6, 2F, 51, 58 and 59 (PROTOCOL.md) and the types of the song table.
    std::set<int> accepted = table.expectedMeta;
    accepted.insert({0x01, 0x02, 0x03, 0x06, 0x2F, 0x51, 0x58, 0x59});

    // Everything the rows need, gathered once: notes per (track, channel, pitch) and the meta events.
    std::map<int, std::map<std::pair<int, int>, Line>> notes;  // track -> (channel 1-16, pitch)
    std::vector<std::pair<Num, Num>> tempos;                 // tick, microseconds
    std::vector<std::pair<Num, std::string>> meters;
    for (int t = 0; t < static_cast<int>(s.tracks.size()); ++t) {
        std::size_t place = 0;
        for (const Raw& e : s.tracks[static_cast<std::size_t>(t)]) {
            ++place;
            const bool tempo = e.status == 0xFF && e.a == 0x51, meter = e.status == 0xFF && e.a == 0x58;
            const bool foreign = e.status == 0xFF && accepted.count(e.a) == 0;
            if (t == table.conductor && (e.status != 0xFF || foreign)) out.fail(6, "conductor track with other events");
            if (e.status == 0xF0 || e.status == 0xF7) out.fail(3, "SysEx");
            if (e.status == 0xFF) {
                static const std::map<int, std::size_t> sizes{{0x51, 3}, {0x58, 4}, {0x59, 2}};
                const auto size = sizes.find(e.a);
                const bool wrong = size != sizes.end() && size->second != e.text.size();
                if (wrong) out.fail(3, "meta event of a wrong length");
                if (wrong && (tempo || meter)) out.fail(4, "unreadable tempo or meter");
                if (foreign) out.fail(3, "meta event not expected");
                if (tempo && !wrong) { Cursor c(e.text, 0, 3); tempos.push_back({e.tick, c.big(3)}); }
                if (meter && !wrong) meters.push_back({e.tick, e.text.substr(0, 2)});
                continue;
            }
            const int family = e.status / 16, channel = e.status % 16 + 1;
            if (family == 9 && e.b > 0) notes[t][{channel, e.a}].starts.push_back({e.tick, place});
            else if (family == 8 || family == 9) notes[t][{channel, e.a}].ends.push_back({e.tick, place});
        }
    }

    // Q4
    const double exact = 60000000.0 / table.bpm;
    const Num target = static_cast<Num>(std::floor(exact + 0.5));
    if (tempos.empty() || meters.empty()) out.fail(4, "tempo or meter missing");
    for (const auto& [tick, us] : tempos)
        if (tick != 0 || std::abs(us - target) > 1 || us != tempos.front().second) out.fail(4, "tempo");
    for (const auto& [tick, sign] : meters)
        if (tick != 0 || sign != std::string("\x04\x02")) out.fail(4, "meter");

    std::set<Num> spans;
    std::map<std::string, std::vector<Num>> played;
    for (const auto& [track, lines] : notes) {
        const auto role = std::find_if(table.roles.begin(), table.roles.end(), [t = track](const Role& r) { return r.track == t; });
        const bool mapped = role != table.roles.end();
        for (const auto& [key, line] : lines) {
            const auto [channel, pitch] = key;
            // Pair: each end belongs to the first start without an end. At one tick the start must stand before the end.
            std::vector<Num> endOf;
            for (const Point& end : line.ends) {
                if (end.tick > whole) out.fail(5, "end after bar 32");
                if (endOf.size() == line.starts.size()) continue;  // nothing to end
                const Point& start = line.starts[endOf.size()];
                const bool zero = start.tick == end.tick && start.place < end.place;
                if (zero) out.fail(8, "note of no length");
                if (zero || start.tick < end.tick) endOf.push_back(end.tick);
            }
            if (endOf.size() < line.starts.size()) out.fail(3, "a note never ends");
            for (std::size_t i = 0; i < line.starts.size(); ++i) {
                const Num start = line.starts[i].tick;
                if (start >= whole) out.fail(5, "start after bar 32");
                else spans.insert(start / (32 * quarter));
                if (i + 1 == line.starts.size()) break;
                const Num next = line.starts[i + 1].tick;
                if (start == next) out.fail(8, "same start twice");
                else if (channel != 10 && (i >= endOf.size() || endOf[i] > next)) out.fail(8, "overlap");
            }
            if (line.starts.empty()) continue;
            if (!mapped) {
                if (track != table.conductor) out.fail(6, "notes on a track without a role");
                continue;
            }
            if (channel != role->channel) out.fail(6, "role on a second channel");
            else for (const Point& start : line.starts) played[role->name].push_back(start.tick);
            if (role->drums ? table.drumNotes.count(pitch) == 0 : (pitch < role->low || pitch > role->high)) out.fail(8, "pitch not allowed");
        }
    }
    if (spans.size() != 4) out.fail(5, "a span of 8 bars without an onset");
    for (const auto& a : table.roles) {
        if ((a.channel == 10) != a.drums) out.fail(6, "channel 10 is for drums only");
        for (const auto& b : table.roles)
            if (&a != &b && (a.channel == b.channel || a.track == b.track)) out.fail(6, "two roles on one channel or track");
    }
    for (const auto& [sectionName, roleName] : table.required) {
        const std::vector<Num>& starts = played[roleName];
        if (starts.empty()) out.fail(6, "a required role is empty");
        const auto section = std::find_if(table.sections.begin(), table.sections.end(), [name = sectionName](const Section& x) { return x.name == name; });
        const Num from = 4 * quarter * (section->firstBar - 1), to = 4 * quarter * section->lastBar;
        if (std::none_of(starts.begin(), starts.end(), [&](Num x) { return from <= x && x < to; })) out.fail(7, "a required role is silent in a section");
    }
}

}  // namespace q18
