// MG-2134: first implementation of Q3-Q8, on the MG-1037 oracle reader (tests/oracles/fileformat/smf.h).
#include <cmath>
#include <cstdint>
#include <deque>

#include "../fileformat/smf.h"
#include "q18.h"

namespace q18 {

namespace {

using oracle::EvKind;
using oracle::Event;

std::string at(std::int64_t tick, std::size_t track) { return " at tick " + std::to_string(tick) + ", track " + std::to_string(track); }

const Role* roleOfTrack(const Table& t, std::size_t track) {
    for (const auto& r : t.roles)
        if (r.track == static_cast<int>(track)) return &r;
    return nullptr;
}

// The meta events that Q3 expects, in research's reading of it (PROTOCOL.md): text, copyright, track name, marker, end of
// track, tempo, time signature, key signature, and what the sealed table lists. Q6 allows only these on the conductor track.
bool expectedMeta(const Table& t, int type) {
    switch (type) {
        case 0x01: case 0x02: case 0x03: case 0x06: case 0x2F: case 0x51: case 0x58: case 0x59: return true;
        default: return t.expectedMeta.count(type) > 0;
    }
}

void unreadable(Answer& out, const std::string& why) {
    for (int row = 3; row <= 8; ++row) out.fail(row, "unreadable: " + why);
    out.reports.push_back("Q3: unreadable: " + why);
}

// Q3 lifecycle and Q8 for one track, tick by tick. A note-off first ends a note that started at an earlier tick (abutting
// notes, in either file order), the earliest one when several are open. With none, it ends a note that
// started just before it at the same tick: a zero-length note.
void walkNotes(const std::vector<Event>& events, std::size_t track, const Role* role, const Table& table, Answer& out) {
    struct Key { std::deque<std::int64_t> earlier, now; bool started = false; };
    std::map<std::pair<int, int>, Key> keys;  // channel, pitch
    for (std::size_t i = 0; i < events.size();) {
        const std::int64_t tick = events[i].tick;
        for (; i < events.size() && events[i].tick == tick; ++i) {
            const Event& e = events[i];
            if (e.kind != EvKind::NoteOff && e.kind != EvKind::NoteOn) continue;
            Key& k = keys[{e.ch, e.key}];
            if (e.kind == EvKind::NoteOff) {
                if (!k.earlier.empty()) k.earlier.pop_front();
                else if (!k.now.empty()) {
                    k.now.pop_front();
                    out.fail(8, "zero-length note" + at(tick, track));
                } else out.reports.push_back("Q3: orphan note-off" + at(tick, track));
                continue;
            }
            if (k.started) out.fail(8, "two notes of pitch " + std::to_string(e.key) + " start together" + at(tick, track));
            k.started = true;
            k.now.push_back(tick);
            if (e.vel < 1 || e.vel > 127) out.fail(8, "velocity " + std::to_string(e.vel) + at(tick, track));
            if (role && role->drums && !table.drumNotes.count(e.key)) out.fail(8, "drum note " + std::to_string(e.key) + " is not in the table" + at(tick, track));
            if (role && !role->drums && (e.key < role->low || e.key > role->high)) out.fail(8, "pitch " + std::to_string(e.key) + " is outside the range of " + role->name + at(tick, track));
        }
        for (auto& [key, k] : keys) {
            if (k.started && !k.earlier.empty()) {
                if (key.first == 9) out.reports.push_back("Q8: drum overlap" + at(tick, track));
                else out.fail(8, "pitch " + std::to_string(key.second) + " starts while it still sounds" + at(tick, track));
            }
            k.earlier.insert(k.earlier.end(), k.now.begin(), k.now.end());
            k.now.clear();
            k.started = false;
        }
    }
    for (const auto& [key, k] : keys)
        for (const std::int64_t tick : k.earlier) {
            out.fail(3, "note-on without note-off" + at(tick, track));
            out.reports.push_back("Q8: dangling note" + at(tick, track));
        }
}

}  // namespace

void judgeFirst(const std::string& midi, const Table& table, Answer& out) {
    oracle::SmfFile f;
    try {
        f = oracle::parseSmf(midi);
    } catch (const oracle::SmfError& e) {
        unreadable(out, e.what());
        return;
    }
    if (f.division <= 0) {
        unreadable(out, "no ticks per quarter");
        return;
    }
    const std::int64_t bar = 4 * static_cast<std::int64_t>(f.division), whole = kBars * bar;
    if (f.format != 1) out.fail(3, "format " + std::to_string(f.format));

    int tempos = 0, meters = 0;
    const long long wanted = std::llround(60000000.0 / table.bpm);
    std::set<long long> values;
    std::vector<int> spanOnsets(4, 0);
    std::map<std::string, std::vector<std::int64_t>> onsets;  // role -> ticks on its track and channel
    for (std::size_t t = 0; t < f.tracks.size(); ++t) {
        const Role* role = roleOfTrack(table, t);
        int notes = 0;
        for (const Event& e : f.tracks[t]) {
            if (e.kind == EvKind::Sysex) out.fail(3, "SysEx" + at(e.tick, t));
            if (e.kind == EvKind::Meta) {
                const auto n = e.data.size();
                if ((e.type == 0x51 && n != 3) || (e.type == 0x58 && n != 4) || (e.type == 0x59 && n != 2)) {
                    out.fail(3, "malformed meta event" + at(e.tick, t));
                    if (e.type != 0x59) out.fail(4, "malformed tempo or time signature" + at(e.tick, t));
                } else if (e.type == 0x51) {
                    const auto b = [&](std::size_t i) { return static_cast<long long>(static_cast<unsigned char>(e.data[i])); };
                    const long long us = b(0) * 65536 + b(1) * 256 + b(2);
                    if (e.tick > 0) out.fail(4, "later tempo" + at(e.tick, t));
                    else if (us < wanted - 1 || us > wanted + 1) out.fail(4, "tempo " + std::to_string(us) + ", wanted " + std::to_string(wanted));
                    ++tempos;
                    values.insert(us);
                } else if (e.type == 0x58) {
                    if (e.tick > 0 || e.data[0] != 4 || e.data[1] != 2) out.fail(4, "time signature other than 4/4 at tick 0" + at(e.tick, t));
                    ++meters;
                }
                if (!expectedMeta(table, e.type)) out.fail(3, "unexpected meta event " + std::to_string(e.type) + at(e.tick, t));
                if (e.type == 0x06) out.reports.push_back("Q7: marker" + at(e.tick, t));
            }
            if (static_cast<int>(t) == table.conductor && !(e.kind == EvKind::Meta && expectedMeta(table, e.type)))
                out.fail(6, "the conductor track holds more than the expected meta events" + at(e.tick, t));
            if (e.kind == EvKind::NoteOff && e.tick > whole) out.fail(5, "note-off after the end" + at(e.tick, t));
            if (e.kind != EvKind::NoteOn) continue;
            ++notes;
            if (e.tick >= whole) out.fail(5, "note-on at or after the end" + at(e.tick, t));
            else ++spanOnsets[static_cast<std::size_t>(e.tick / (8 * bar))];
            if (role && role->channel == e.ch + 1) onsets[role->name].push_back(e.tick);
            else if (role) out.fail(6, role->name + " has a note on channel " + std::to_string(e.ch + 1) + at(e.tick, t));
        }
        if (!role && static_cast<int>(t) != table.conductor) {
            if (notes > 0) out.fail(6, "extra track " + std::to_string(t) + " has notes");
            else out.reports.push_back("Q6: extra empty track " + std::to_string(t));
        }
        walkNotes(f.tracks[t], t, role, table, out);
    }
    if (tempos == 0) out.fail(4, "no tempo at tick 0");
    if (values.size() > 1) out.fail(4, "conflicting tempos");
    if (tempos > 1 && values.size() == 1) out.reports.push_back("Q4: the tempo is repeated");
    if (meters == 0) out.fail(4, "no 4/4 at tick 0");
    for (std::size_t j = 0; j < 4; ++j)
        if (spanOnsets[j] == 0) out.fail(5, "no onset in bars " + std::to_string(8 * j + 1) + "-" + std::to_string(8 * j + 8));

    std::set<int> channels, tracks;
    for (const auto& r : table.roles) {
        if (r.drums != (r.channel == 10)) out.fail(6, r.name + " is mapped to channel " + std::to_string(r.channel));
        if (!channels.insert(r.channel).second || !tracks.insert(r.track).second) out.fail(6, r.name + " shares its channel or track");
    }
    std::set<std::string> neededRoles;
    for (const auto& [section, role] : table.required) {
        neededRoles.insert(role);
        for (const auto& s : table.sections) {
            if (s.name != section) continue;
            int n = 0;
            for (const std::int64_t tick : onsets[role]) n += tick >= (s.firstBar - 1) * bar && tick < s.lastBar * bar;
            if (n == 0) out.fail(7, role + " has no onset in section " + section);
        }
    }
    for (const auto& role : neededRoles)
        if (onsets[role].empty()) out.fail(6, "required role " + role + " is empty");
}

}  // namespace q18
