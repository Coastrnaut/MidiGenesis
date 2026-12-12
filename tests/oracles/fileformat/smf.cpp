// Independent Standard MIDI File reader (MG-861, R6-286). Standard C++20 only; see smf.h.
#include "smf.h"

#include <algorithm>
#include <cstdio>
#include <deque>
#include <fstream>
#include <map>
#include <sstream>

namespace oracle {
namespace {

unsigned u8(const std::string& b, std::size_t i) { return static_cast<unsigned char>(b[i]); }
std::uint32_t u16(const std::string& b, std::size_t i) { return (u8(b, i) << 8) | u8(b, i + 1); }
std::uint32_t u32(const std::string& b, std::size_t i) {
    return (std::uint32_t(u8(b, i)) << 24) | (u8(b, i + 1) << 16) | (u8(b, i + 2) << 8) | u8(b, i + 3);
}

// MG-1037: refusals name the file offset, the track index and the status byte in effect.
SmfError fault(const std::string& reason, std::size_t off, int track, int status) {
    return SmfError(reason, static_cast<std::int64_t>(off), track, status);
}

std::uint64_t readVlq(const std::string& b, std::size_t& i, std::size_t end, int track, int status) {
    std::uint64_t value = 0;
    for (int n = 0; n < 4; ++n) {
        if (i >= end) throw fault("truncated variable-length quantity", end, track, status);
        unsigned c = u8(b, i++);
        value = (value << 7) | (c & 0x7F);
        if (!(c & 0x80)) return value;
    }
    throw fault("variable-length quantity longer than 4 bytes", i, track, status);
}

int dataLen(unsigned hi) {
    switch (hi) {
        case 0x80: case 0x90: case 0xA0: case 0xB0: case 0xE0: return 2;
        case 0xC0: case 0xD0: return 1;
        default: return 0;
    }
}

std::string hex2(unsigned v) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "%02X", v);
    return buf;
}

std::vector<Event> parseTrack(const std::string& b, std::size_t start, std::size_t end, int trk) {
    std::vector<Event> events;
    std::size_t i = start;
    std::int64_t tick = 0;
    int running = -1;
    while (i < end) {
        tick += static_cast<std::int64_t>(readVlq(b, i, end, trk, running));
        if (i >= end) throw fault("event without status", end, trk, running);
        unsigned status = u8(b, i);
        if (status & 0x80) {
            ++i;
        } else {
            if (running < 0) throw fault("running status without a previous channel status", i, trk, -1);
            status = static_cast<unsigned>(running);
        }
        const int st = static_cast<int>(status);
        if (status == 0xFF) {
            if (i >= end) throw fault("truncated meta event", end, trk, st);
            int mtype = static_cast<int>(u8(b, i));
            ++i;
            std::uint64_t n = readVlq(b, i, end, trk, st);
            if (n > end - i) throw fault("meta event overruns track", end, trk, st);
            Event e;
            e.tick = tick;
            e.kind = EvKind::Meta;
            e.type = mtype;
            e.data = b.substr(i, static_cast<std::size_t>(n));
            events.push_back(std::move(e));
            i += static_cast<std::size_t>(n);
            running = -1;
            if (mtype == 0x2F) {
                if (i != end) throw fault("data after End Of Track", i, trk, -1);
                return events;
            }
            continue;
        }
        if (status == 0xF0 || status == 0xF7) {
            std::uint64_t n = readVlq(b, i, end, trk, st);
            if (n > end - i) throw fault("SysEx overruns track", end, trk, st);
            Event e;
            e.tick = tick;
            e.kind = EvKind::Sysex;
            e.data = b.substr(i, static_cast<std::size_t>(n));
            events.push_back(std::move(e));
            i += static_cast<std::size_t>(n);
            running = -1;
            continue;
        }
        unsigned hi = status & 0xF0;
        int need = dataLen(hi);
        if (need == 0) throw fault("unsupported status byte 0x" + hex2(status), i - 1, trk, st);
        if (i + need > end) throw fault("truncated channel message", end, trk, st);
        unsigned d0 = u8(b, i), d1 = need > 1 ? u8(b, i + 1) : 0;
        if (d0 & 0x80) throw fault("data byte with high bit set", i, trk, st);
        if (d1 & 0x80) throw fault("data byte with high bit set", i + 1, trk, st);
        i += need;
        running = static_cast<int>(status);
        Event e;
        e.tick = tick;
        e.ch = static_cast<int>(status & 0x0F);
        if (hi == 0x90 && d1 > 0) {
            e.kind = EvKind::NoteOn; e.key = int(d0); e.vel = int(d1);
        } else if (hi == 0x80 || hi == 0x90) {
            e.kind = EvKind::NoteOff; e.key = int(d0);
        } else if (hi == 0xB0) {
            e.kind = EvKind::Cc; e.num = int(d0); e.value = int(d1);
        } else if (hi == 0xC0) {
            e.kind = EvKind::Program; e.value = int(d0);
        } else if (hi == 0xD0) {
            e.kind = EvKind::Pressure; e.value = int(d0);
        } else if (hi == 0xA0) {
            e.kind = EvKind::Poly; e.key = int(d0); e.value = int(d1);
        } else {
            e.kind = EvKind::Bend; e.value = int((d1 << 7) | d0) - 8192;
        }
        events.push_back(std::move(e));
    }
    throw fault("track without End Of Track", end, trk, running);
}

}  // namespace

const char* kindName(EvKind k) {
    switch (k) {
        case EvKind::NoteOn: return "note_on";
        case EvKind::NoteOff: return "note_off";
        case EvKind::Cc: return "cc";
        case EvKind::Program: return "program";
        case EvKind::Pressure: return "pressure";
        case EvKind::Poly: return "poly";
        case EvKind::Bend: return "bend";
        case EvKind::Meta: return "meta";
        case EvKind::Sysex: return "sysex";
    }
    return "?";
}

SmfFile parseSmf(const std::string& b) {
    if (b.size() < 14 || b.compare(0, 4, "MThd") != 0) throw fault("missing MThd header", 0, -1, -1);
    std::uint64_t hlen = u32(b, 4);
    if (hlen < 6 || 8 + hlen > b.size()) throw fault("bad header length", 4, -1, -1);
    SmfFile f;
    f.format = static_cast<int>(u16(b, 8));
    std::uint32_t ntrks = u16(b, 10);
    f.division = static_cast<int>(u16(b, 12));
    if (f.format != 0 && f.format != 1 && f.format != 2)
        throw fault("unknown format " + std::to_string(f.format), 8, -1, -1);
    if (f.division & 0x8000) throw fault("SMPTE division not supported by this oracle", 12, -1, -1);
    std::size_t i = static_cast<std::size_t>(8 + hlen);
    while (i < b.size()) {
        const int trk = static_cast<int>(f.tracks.size());
        if (i + 8 > b.size()) throw fault("truncated chunk header", i, trk, -1);
        std::string cid = b.substr(i, 4);
        std::uint64_t clen = u32(b, i + 4);
        // decided from the declared length and the remaining byte count only, before any buffer of that size exists
        if (clen > b.size() - i - 8) throw fault("chunk overruns file", i, trk, -1);
        if (cid == "MTrk") {
            f.tracks.push_back(parseTrack(b, i + 8, static_cast<std::size_t>(i + 8 + clen), trk));
            f.chunks.push_back(b.substr(i + 8, static_cast<std::size_t>(clen)));
        }
        i += static_cast<std::size_t>(8 + clen);
    }
    if (f.tracks.size() != ntrks)
        throw fault("header declares " + std::to_string(ntrks) + " tracks, found " + std::to_string(f.tracks.size()),
                    b.size(), -1, -1);
    return f;
}

std::vector<Span> noteSpans(const std::vector<Event>& events) {
    std::map<std::pair<int, int>, std::deque<const Event*>> open;
    std::vector<Span> spans;
    for (const Event& e : events) {
        if (e.kind == EvKind::NoteOn) {
            open[{e.ch, e.key}].push_back(&e);
        } else if (e.kind == EvKind::NoteOff) {
            auto it = open.find({e.ch, e.key});
            if (it == open.end() || it->second.empty())
                throw SmfError("note-off without note-on at tick " + std::to_string(e.tick));
            const Event* on = it->second.front();
            it->second.pop_front();
            spans.emplace_back(on->tick, e.tick, e.key, on->vel);
        }
    }
    for (const auto& [k, q] : open)
        if (!q.empty()) throw SmfError("note-on without note-off");
    std::sort(spans.begin(), spans.end());
    return spans;
}

std::vector<std::pair<std::int64_t, std::int64_t>> tempoList(const std::vector<Event>& conductor) {
    std::vector<std::pair<std::int64_t, std::int64_t>> out;
    for (const Event& e : conductor)
        if (e.kind == EvKind::Meta && e.type == 0x51) {
            if (e.data.size() < 3) throw SmfError("index out of range");
            auto d = [&](std::size_t k) { return static_cast<std::int64_t>(static_cast<unsigned char>(e.data[k])); };
            out.emplace_back(e.tick, (d(0) << 16) | (d(1) << 8) | d(2));
        }
    if (out.empty()) out.emplace_back(0, 500000);
    return out;
}

std::vector<std::tuple<std::int64_t, int, int>> meterList(const std::vector<Event>& conductor) {
    std::vector<std::tuple<std::int64_t, int, int>> out;
    for (const Event& e : conductor)
        if (e.kind == EvKind::Meta && e.type == 0x58) {
            if (e.data.size() < 2) throw SmfError("index out of range");
            out.emplace_back(e.tick, static_cast<unsigned char>(e.data[0]), 1 << static_cast<unsigned char>(e.data[1]));
        }
    if (out.empty()) out.emplace_back(0, 4, 4);
    return out;
}

double secondsAt(std::int64_t tick, const std::vector<std::pair<std::int64_t, std::int64_t>>& tempos, int ppq) {
    double sec = 0.0;
    std::int64_t prevT = 0, prevUs = 500000;
    for (const auto& [t, us] : tempos) {
        if (t > tick) break;
        sec += static_cast<double>((t - prevT) * prevUs) / ppq / 1e6;
        prevT = t;
        prevUs = us;
    }
    return sec + static_cast<double>((tick - prevT) * prevUs) / ppq / 1e6;
}

std::int64_t barToTick(std::int64_t bar0, std::vector<std::tuple<std::int64_t, int, int>> meters, int ppq) {
    std::sort(meters.begin(), meters.end());
    std::int64_t tick = 0, bar = 0;
    std::tuple<std::int64_t, int, int> cur{0, 4, 4};
    std::size_t k = 0;
    while (bar < bar0) {
        while (k < meters.size() && std::get<0>(meters[k]) <= tick) cur = meters[k++];
        // Python floor division; numerator and denominator are positive here
        tick += static_cast<std::int64_t>(std::get<1>(cur)) * ppq * 4 / std::get<2>(cur);
        ++bar;
    }
    return tick;
}

std::string readFileBytes(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("[Errno 2] No such file or directory: '" + path + "'");
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

}  // namespace oracle
