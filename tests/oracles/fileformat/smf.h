// Independent Standard MIDI File reader of the file-format oracles (MG-861, R6-286).
// Written from the published SMF 1.0 structure (MThd format/ntrks/division, MTrk chunks, variable-length delta times,
// running status, meta FF type len data, SysEx F0/F7 len data). Standard C++20 only; it does not include, link or copy
// the product reader or any other repository parser (independence rule, governance.oracle_independence).
#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

namespace oracle {

// what() is the reason text only (pinned by governance.r6_oracle_smf_parity). MG-1037: a parse refusal also carries the
// 0-based file offset of the first byte that cannot be accepted, the MTrk index (-1 for the header and file-level
// faults) and the status byte in effect (-1 when none).
struct SmfError : std::runtime_error {
    explicit SmfError(const std::string& reason, std::int64_t off = -1, int trk = -1, int st = -1)
        : std::runtime_error(reason), offset(off), track(trk), status(st) {}
    std::int64_t offset = -1;
    int track = -1;
    int status = -1;
};

enum class EvKind { NoteOn, NoteOff, Cc, Program, Pressure, Poly, Bend, Meta, Sysex };

struct Event {
    std::int64_t tick = 0;
    EvKind kind = EvKind::Meta;
    int ch = -1;      // channel messages only
    int key = -1;     // note_on, note_off, poly
    int vel = -1;     // note_on
    int num = -1;     // cc controller number
    int value = 0;    // cc, program, pressure, poly, bend (bend centred at 0)
    int type = -1;    // meta type
    std::string data; // meta / sysex payload bytes
    bool isChannel() const { return kind != EvKind::Meta && kind != EvKind::Sysex; }
    bool operator==(const Event&) const = default;
};

const char* kindName(EvKind k);

struct SmfFile {
    int format = 0;
    int division = 0;
    std::vector<std::vector<Event>> tracks;
    std::vector<std::string> chunks;  // raw MTrk bodies, in track order
};

// Parses a whole file; throws SmfError with the same reason texts as the Python reference oracle.
SmfFile parseSmf(const std::string& bytes);

// (on tick, off tick, key, velocity), first-in first-out pairing per (channel, key), sorted.
using Span = std::tuple<std::int64_t, std::int64_t, int, int>;
std::vector<Span> noteSpans(const std::vector<Event>& events);

// Conductor helpers: (tick, us per quarter) with default (0, 500000); (tick, numerator, denominator) with default 4/4.
std::vector<std::pair<std::int64_t, std::int64_t>> tempoList(const std::vector<Event>& conductor);
std::vector<std::tuple<std::int64_t, int, int>> meterList(const std::vector<Event>& conductor);
// Seconds at a tick from the stepwise tempo list, same floating-point operation order as the Python reference.
double secondsAt(std::int64_t tick, const std::vector<std::pair<std::int64_t, std::int64_t>>& tempos, int ppq);
// 0-based bar index to tick, from meter changes that sit on bar boundaries.
std::int64_t barToTick(std::int64_t bar0, std::vector<std::tuple<std::int64_t, int, int>> meters, int ppq);

// Reads a whole file as bytes; throws std::runtime_error naming the file.
std::string readFileBytes(const std::string& path);

}  // namespace oracle
