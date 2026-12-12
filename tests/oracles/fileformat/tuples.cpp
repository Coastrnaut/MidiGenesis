// Note-tuple layer of the independent SMF oracle (MG-1037). Standard C++20 only; see tuples.h.
#include "tuples.h"

#include <algorithm>
#include <cstdio>
#include <deque>
#include <map>

namespace oracle {

PairReport pairNotes(const std::vector<Event>& events, int trackIndex) {
    PairReport r;
    std::map<std::pair<int, int>, std::deque<const Event*>> open;
    std::int64_t eot = 0;
    for (const Event& e : events) {
        eot = e.tick;  // the last event of a parsed track is its End Of Track
        if (e.kind == EvKind::NoteOn) {
            open[{e.ch, e.key}].push_back(&e);
        } else if (e.kind == EvKind::NoteOff) {
            auto it = open.find({e.ch, e.key});
            if (it == open.end() || it->second.empty()) {
                Flag f;
                f.name = "unmatched_off";
                f.track = trackIndex;
                f.tick = e.tick;
                f.key = e.key;
                f.ch = e.ch;
                r.flags.push_back(f);
                continue;
            }
            const Event* on = it->second.front();
            it->second.pop_front();
            r.notes.push_back({on->tick, e.tick, on->ch, on->key, on->vel, false});
        }
    }
    for (const auto& [k, q] : open)
        for (const Event* on : q) {
            r.notes.push_back({on->tick, eot, on->ch, on->key, on->vel, true});
            Flag f;
            f.name = "unclosed_note";
            f.track = trackIndex;
            f.tick = on->tick;
            f.key = on->key;
            f.ch = on->ch;
            r.flags.push_back(f);
        }
    return r;
}

namespace {

// Exact t * 480 / division; false when the product has a remainder.
bool scale(std::int64_t t, int division, std::int64_t& out) {
    const std::int64_t p = t * 480;
    if (p % division != 0) return false;
    out = p / division;
    return true;
}

Flag ppqFlag(int track, std::int64_t tick, int division) {
    Flag f;
    f.name = "ppq_not_integral";
    f.track = track;
    f.tick = tick;
    f.division = division;
    return f;
}

std::string jsonString(const std::string& s) {
    std::string o = "\"";
    for (unsigned char c : s) {
        if (c == '"' || c == '\\') {
            o += '\\';
            o += static_cast<char>(c);
        } else if (c < 0x20) {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\u%04X", c);
            o += buf;
        } else {
            o += static_cast<char>(c);
        }
    }
    return o + "\"";
}

}  // namespace

TupleReport readTuples(const SmfFile& f) {
    TupleReport r;
    const int div = f.division;
    // Tempo and meter maps from track 0, scaled apart from the tuples.
    if (!f.tracks.empty()) {
        for (const auto& [t, us] : tempoList(f.tracks[0])) {
            std::int64_t s = 0;
            if (scale(t, div, s)) r.tempo.emplace_back(s, us);
            else r.flags.push_back(ppqFlag(0, t, div));
        }
        for (const auto& [t, n, d] : meterList(f.tracks[0])) {
            std::int64_t s = 0;
            if (scale(t, div, s)) r.meter.emplace_back(s, n, d);
            else r.flags.push_back(ppqFlag(0, t, div));
        }
    }
    std::map<std::string, std::vector<int>> byName;
    std::vector<int> unnamed;
    for (std::size_t ti = 0; ti < f.tracks.size(); ++ti) {
        const auto& ev = f.tracks[ti];
        const int index = static_cast<int>(ti);
        std::string name;
        bool named = false;
        int program = -1;
        bool hasNote = false;
        for (const Event& e : ev) {
            if (!named && e.kind == EvKind::Meta && e.type == 0x03) {
                name = e.data;
                named = true;
            }
            if (program < 0 && e.kind == EvKind::Program) program = e.value;
            if (e.kind == EvKind::NoteOn) hasNote = true;
        }
        if (hasNote) {
            if (named) byName[name].push_back(index);
            else unnamed.push_back(index);
        }
        PairReport pr = pairNotes(ev, index);
        r.flags.insert(r.flags.end(), pr.flags.begin(), pr.flags.end());
        for (const PairedNote& n : pr.notes) {
            std::int64_t on = 0, off = 0;
            bool okOn = scale(n.on, div, on), okOff = scale(n.off, div, off);
            if (!okOn) r.flags.push_back(ppqFlag(index, n.on, div));
            if (!okOff) r.flags.push_back(ppqFlag(index, n.off, div));
            if (!okOn || !okOff) continue;  // no rounded tuple
            r.tuples.push_back({name, index, program, n.key, on, off - on, n.vel});
        }
    }
    if (!unnamed.empty()) {
        Flag fl;
        fl.name = "track_id_ambiguous";
        fl.reason = "missing";
        fl.tracks = unnamed;
        fl.track = unnamed.front();
        r.flags.push_back(fl);
    }
    for (const auto& [n, idx] : byName)
        if (idx.size() > 1) {
            Flag fl;
            fl.name = "track_id_ambiguous";
            fl.reason = "duplicate";
            fl.tracks = idx;
            fl.track = idx.front();
            r.flags.push_back(fl);
        }
    std::sort(r.tuples.begin(), r.tuples.end(), [](const NoteTuple& a, const NoteTuple& b) {
        return std::tie(a.index, a.onset, a.pitch, a.duration, a.velocity) <
               std::tie(b.index, b.onset, b.pitch, b.duration, b.velocity);
    });
    std::sort(r.flags.begin(), r.flags.end(), [](const Flag& a, const Flag& b) {
        return std::tie(a.name, a.track, a.tick, a.key) < std::tie(b.name, b.track, b.tick, b.key);
    });
    return r;
}

bool inRegion(std::int64_t onset, std::int64_t start, std::int64_t end) { return onset >= start && onset < end; }

std::string barsText(const SmfFile& f) {
    const std::int64_t div = f.division;
    std::vector<std::pair<std::int64_t, std::int64_t>> tempo;
    std::vector<std::tuple<std::int64_t, int, int>> meter;
    if (!f.tracks.empty()) {
        for (const auto& t : tempoList(f.tracks[0])) tempo.push_back(t);
        for (const auto& m : meterList(f.tracks[0])) meter.push_back(m);
    }
    std::int64_t end = 0;
    for (const auto& tr : f.tracks)
        for (const Event& e : tr)
            if (e.kind == EvKind::Meta && e.type == 0x2F) end = std::max(end, e.tick);
    auto micros = [&](std::int64_t tick) {
        std::int64_t num = 0, at = 0, us = 500000;
        for (const auto& [t, u] : tempo) {
            if (t >= tick) break;
            num += (t - at) * us;
            at = t;
            us = u;
        }
        num += (tick - at) * us;
        return (num + div / 2) / div;
    };
    std::string o;
    int num = 4, den = 4;
    std::int64_t t = 0;
    for (int bar = 1; t < end; ++bar) {
        for (const auto& [mt, n, d] : meter)
            if (mt <= t) { num = n; den = d; }
        o += "bar " + std::to_string(bar) + " tick " + std::to_string(t) + " us " + std::to_string(micros(t)) + "\n";
        const std::int64_t len = num * 4 * div / den;
        if (len <= 0) break;
        t += len;
    }
    o += "end tick " + std::to_string(end) + " us " + std::to_string(micros(end)) + "\n";
    return o;
}

std::string tuplesJson(const TupleReport& r) {
    std::string o = "{\n \"ppq\": 480,\n \"tempo\": [";
    for (std::size_t k = 0; k < r.tempo.size(); ++k)
        o += (k ? ", [" : "[") + std::to_string(r.tempo[k].first) + ", " + std::to_string(r.tempo[k].second) + "]";
    o += "],\n \"meter\": [";
    for (std::size_t k = 0; k < r.meter.size(); ++k) {
        const auto& [t, n, d] = r.meter[k];
        o += (k ? ", [" : "[") + std::to_string(t) + ", " + std::to_string(n) + ", " + std::to_string(d) + "]";
    }
    o += "],\n";
    if (r.tuples.empty()) {
        o += " \"tuples\": [],\n";
    } else {
        o += " \"tuples\": [\n";
        for (std::size_t k = 0; k < r.tuples.size(); ++k) {
            const NoteTuple& t = r.tuples[k];
            o += "  {\"track\": " + jsonString(t.track) + ", \"index\": " + std::to_string(t.index) +
                 ", \"program\": " + (t.program < 0 ? std::string("\"none\"") : std::to_string(t.program)) +
                 ", \"pitch\": " + std::to_string(t.pitch) + ", \"onset\": " + std::to_string(t.onset) +
                 ", \"duration\": " + std::to_string(t.duration) + ", \"velocity\": " + std::to_string(t.velocity) +
                 "}" + (k + 1 < r.tuples.size() ? ",\n" : "\n");
        }
        o += " ],\n";
    }
    if (r.flags.empty()) {
        o += " \"flags\": []\n";
    } else {
        o += " \"flags\": [\n";
        for (std::size_t k = 0; k < r.flags.size(); ++k) {
            const Flag& f = r.flags[k];
            o += "  {\"flag\": " + jsonString(f.name);
            if (f.name == "track_id_ambiguous") {
                o += ", \"reason\": " + jsonString(f.reason) + ", \"tracks\": [";
                for (std::size_t n = 0; n < f.tracks.size(); ++n) o += (n ? ", " : "") + std::to_string(f.tracks[n]);
                o += "]";
            } else {
                o += ", \"track\": " + std::to_string(f.track) + ", \"tick\": " + std::to_string(f.tick);
                if (f.name == "ppq_not_integral") o += ", \"division\": " + std::to_string(f.division);
                else o += ", \"key\": " + std::to_string(f.key);
            }
            o += std::string("}") + (k + 1 < r.flags.size() ? ",\n" : "\n");
        }
        o += " ]\n";
    }
    return o + "}";
}

}  // namespace oracle
