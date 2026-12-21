// MG-2204: album cue sheet and transition preview (see midigenesis/composer/album_cues.h). Qt-free, no I/O.
#include "midigenesis/composer/album_cues.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <utility>

namespace mg::album {

namespace {

constexpr int kDrumChannel = kPercussionChannel;

double secondsOf(std::int64_t ms) { return static_cast<double>(ms) / 1000.0; }

// Seconds as "S.mmm" (always three decimals).
std::string secondsText(std::int64_t ms) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%lld.%03lld", static_cast<long long>(ms / 1000), static_cast<long long>(ms % 1000));
    return buf;
}

std::string csvField(const std::string& s) {
    if (s.find_first_of(",\"\r\n") == std::string::npos) return s;
    std::string out = "\"";
    for (char c : s) {
        if (c == '"') out += '"';
        out += c;
    }
    return out + "\"";
}

Tick latestNoteEnd(const Composition& c) {
    Tick end = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) end = std::max(end, n.end());
    return end;
}

double lengthSeconds(const Composition& c) { return c.timeMap.tickToSeconds(latestNoteEnd(c)); }

Status checkRange(std::int64_t ms, bool zeroAllowed, const char* code, const std::string& what) {
    if (ms > kMaxCueMs || ms < 0 || (!zeroAllowed && ms == 0))
        return Status::fail(code, what + (zeroAllowed ? " must be from 0 to 600 seconds" : " must be above 0 and at most 600 seconds"));
    return okStatus();
}

// One part of the preview: the notes and controllers of `song` in [from, to] seconds, shifted to start at `offset`.
struct PartInput {
    const Composition* song = nullptr;
    double from = 0.0, to = 0.0, offset = 0.0;
    std::string label;
};

}  // namespace

std::optional<std::int64_t> parseSecondsMs(std::string_view text) {
    if (text.empty() || text.size() > 12) return std::nullopt;
    std::int64_t whole = 0;
    std::size_t i = 0;
    for (; i < text.size() && text[i] != '.'; ++i) {
        if (text[i] < '0' || text[i] > '9') return std::nullopt;
        whole = whole * 10 + (text[i] - '0');
    }
    if (i == 0) return std::nullopt;
    std::int64_t frac = 0;
    if (i < text.size()) {
        const std::size_t digits = text.size() - i - 1;
        if (digits == 0 || digits > 3) return std::nullopt;
        for (std::size_t k = i + 1; k < text.size(); ++k) {
            if (text[k] < '0' || text[k] > '9') return std::nullopt;
            frac = frac * 10 + (text[k] - '0');
        }
        for (std::size_t k = digits; k < 3; ++k) frac *= 10;
    }
    return whole * 1000 + frac;
}

std::string clockText(std::int64_t ms) {
    char buf[48];
    const long long h = ms / 3600000, m = ms / 60000 % 60, s = ms / 1000 % 60, f = ms % 1000;
    std::snprintf(buf, sizeof buf, "%lld:%02lld:%02lld.%03lld", h, m, s, f);
    return buf;
}

std::int64_t songLengthMs(const Composition& c) { return std::llround(lengthSeconds(c) * 1000.0); }

Result<CueSheet> cueSheet(const Album& a, const std::vector<const Composition*>& scores, const std::vector<std::string>& revisions,
                          const CueOptions& opt) {
    CueSheet s;
    const std::size_t n = a.tracks.size();
    const std::size_t transitions = n == 0 ? 0 : n - 1;
    if (opt.gapsMs) {
        s.gapRule = "list";
        if (opt.gapsMs->size() != transitions)
            return Result<CueSheet>::fail("studio.usage.gap", "--gaps needs exactly one value per transition (" + std::to_string(transitions) +
                                                                  " for " + std::to_string(n) + " songs), got " + std::to_string(opt.gapsMs->size()));
        for (auto g : *opt.gapsMs)
            if (auto st = checkRange(g, true, "studio.usage.gap", "every gap"); !st.ok()) return Result<CueSheet>(st.error());
    } else if (auto st = checkRange(opt.gapMs, true, "studio.usage.gap", "the gap"); !st.ok()) {
        return Result<CueSheet>(st.error());
    }
    std::int64_t start = 0;
    for (std::size_t i = 0; i < n; ++i) {
        const Composition* c = i < scores.size() ? scores[i] : nullptr;
        if (!c)
            return Result<CueSheet>::fail("ws.album.cue_track", "track " + std::to_string(i + 1) + " '" + a.tracks[i].id +
                                                                    "' has no song yet, so its length is not known; add its song first");
        CueRow r;
        r.position = static_cast<int>(i + 1);
        r.id = a.tracks[i].id;
        r.title = a.tracks[i].title;
        r.songRevision = i < revisions.size() ? revisions[i] : std::string();
        r.startMs = start;
        r.lengthMs = songLengthMs(*c);
        r.gapMs = i + 1 == n ? 0 : (opt.gapsMs ? (*opt.gapsMs)[i] : opt.gapMs);
        start += r.lengthMs + r.gapMs;
        s.rows.push_back(std::move(r));
    }
    s.totalMs = start;
    return s;
}

Json cueSheetJson(const CueSheet& s) {
    Json j = Json::object();
    j["schema"] = kCueSheetSchema;
    j["gap_rule"] = s.gapRule;
    j["length_rule"] = "latest note end through the tempo map, to the millisecond";
    Json rows = Json::array();
    for (const auto& r : s.rows) {
        Json o = Json::object();
        o["position"] = r.position;
        o["id"] = r.id;
        o["title"] = r.title;
        o["song_revision"] = r.songRevision;
        o["start"] = clockText(r.startMs);
        o["start_seconds"] = secondsOf(r.startMs);
        o["length_seconds"] = secondsOf(r.lengthMs);
        o["gap_seconds"] = secondsOf(r.gapMs);
        rows.push(o);
    }
    j["rows"] = rows;
    j["total"] = clockText(s.totalMs);
    j["total_seconds"] = secondsOf(s.totalMs);
    return j;
}

std::string cueSheetCsv(const CueSheet& s) {
    std::string out = "position,id,title,start,start_seconds,length_seconds,gap_seconds\n";
    for (const auto& r : s.rows)
        out += std::to_string(r.position) + "," + csvField(r.id) + "," + csvField(r.title) + "," + clockText(r.startMs) + "," +
               secondsText(r.startMs) + "," + secondsText(r.lengthMs) + "," + secondsText(r.gapMs) + "\n";
    return out;
}

Result<TransitionPreview> transitionPreview(const Composition& a, const Composition& b, const TransitionOptions& opt) {
    if (auto st = checkRange(opt.tailMs, false, "studio.usage.window", "--tail"); !st.ok()) return Result<TransitionPreview>(st.error());
    if (auto st = checkRange(opt.headMs, false, "studio.usage.window", "--head"); !st.ok()) return Result<TransitionPreview>(st.error());
    if (auto st = checkRange(opt.gapMs, true, "studio.usage.gap", "the gap"); !st.ok()) return Result<TransitionPreview>(st.error());

    const double la = lengthSeconds(a), lb = lengthSeconds(b);
    PartInput pa{&a, std::max(0.0, la - secondsOf(opt.tailMs)), la, 0.0, opt.fromLabel};
    const double offB = (pa.to - pa.from) + secondsOf(opt.gapMs);
    PartInput pb{&b, 0.0, std::min(lb, secondsOf(opt.headMs)), offB, opt.toLabel};

    TransitionPreview out;
    Composition& c = out.song;
    c.title = "Transition " + opt.fromLabel + " to " + opt.toLabel;
    c.timeMap = TimeMap(kTransitionPpq);
    c.key = a.key;
    c.keyDeclared = a.keyDeclared;

    // Tempo map: the tempo in force at each window start at the part start, then the changes inside the window.
    std::vector<std::pair<double, std::uint32_t>> tempos;
    for (const PartInput* p : {&pa, &pb}) {
        const TimeMap& m = p->song->timeMap;
        tempos.emplace_back(p->offset, m.microsAt(m.secondsToTick(p->from)));
        for (const auto& t : m.tempos()) {
            const double s = m.tickToSeconds(t.tick);
            if (s > p->from && s < p->to) tempos.emplace_back(p->offset + (s - p->from), t.microsPerQuarter);
        }
    }
    for (const auto& [sec, micros] : tempos) c.timeMap.setTempoMicros(c.timeMap.secondsToTick(sec), micros);
    const auto at = [&c](double sec) { return c.timeMap.secondsToTick(sec); };

    std::map<int, int> used;  // channel -> program of the first track on it
    for (const PartInput* p : {&pa, &pb}) {
        const bool second = p == &pb;
        const TimeMap& m = p->song->timeMap;
        const Tick partStart = at(p->offset);
        std::size_t partNotes = 0;
        for (const auto& src : p->song->tracks) {
            if (src.muted) continue;  // the preview plays what the song plays
            mg::Track t;
            t.name = p->label + ": " + (src.name.empty() ? roleName(src.role) : src.name);
            t.role = src.role;
            t.channel = src.channel;
            t.program = src.program;
            t.engine = src.engine;
            for (const auto& n : src.notes) {
                const double s = std::max(m.tickToSeconds(n.start), p->from);
                const double e = std::min(m.tickToSeconds(n.end()), p->to);
                if (e <= s) continue;
                Note x = n;
                x.start = at(p->offset + (s - p->from));
                x.duration = at(p->offset + (e - p->from)) - x.start;
                if (x.duration <= 0) continue;
                x.locked = false;
                x.motifId.clear();
                t.notes.push_back(x);
            }
            if (t.notes.empty()) continue;
            // Controllers: the last value of each kind before the window at the part start, the ones inside shifted. The
            // program in force where the window starts is the track's program.
            std::map<std::pair<int, int>, ControlEvent> carried;
            std::vector<ControlEvent> inside;
            for (const auto& ce : src.controls) {
                const double s = m.tickToSeconds(ce.tick);
                if (ce.type == ControlType::ProgramChange && s <= p->from) {
                    t.program = ce.a;
                } else if (s < p->from) {
                    const bool keyed = ce.type == ControlType::ControlChange || ce.type == ControlType::PolyPressure;
                    carried[{static_cast<int>(ce.type), keyed ? ce.a : 0}] = ce;
                } else if (s <= p->to) {
                    ControlEvent x = ce;
                    x.tick = at(p->offset + (s - p->from));
                    inside.push_back(x);
                }
            }
            for (auto& [k, ce] : carried) {
                ce.tick = partStart;
                t.controls.push_back(ce);
            }
            for (const auto& ce : inside) t.controls.push_back(ce);

            TransitionChannel tc;
            tc.track = t.name;
            const int program = t.program;
            if (second) {
                const auto it = used.find(t.channel);
                if (it != used.end() && it->second != program) {
                    int free = -1;
                    if (t.channel != kDrumChannel)
                        for (int ch = 0; ch < 16 && free < 0; ++ch)
                            if (ch != kDrumChannel && !used.count(ch)) free = ch;
                    if (free >= 0) {
                        t.channel = free;
                    } else {  // the channel is shared: its first program at tick 0, this part's program where it starts
                        t.program = it->second;
                        t.controls.push_back(ControlEvent{partStart, ControlType::ProgramChange, program, 0});
                        tc.programResent = true;
                    }
                }
            }
            used.emplace(t.channel, t.program);
            tc.channel = t.channel;
            tc.program = program;
            out.channels.push_back(tc);
            t.id = c.allocateId();
            for (auto& n : t.notes) n.id = c.allocateId();
            t.sortEvents();
            partNotes += t.notes.size();
            c.tracks.push_back(std::move(t));
        }
        TransitionPart& part = second ? out.to : out.from;
        part.fromMs = std::llround(p->from * 1000.0);
        part.toMs = std::llround(p->to * 1000.0);
        part.startBpm = 60000000.0 / m.microsAt(m.secondsToTick(p->from));
        part.notes = partNotes;
    }
    out.secondStartsMs = std::llround(offB * 1000.0);
    return out;
}

Json transitionJson(const TransitionPreview& p, std::int64_t gapMs) {
    const auto partJson = [](const TransitionPart& part) {
        Json j = Json::object();
        Json w = Json::array();
        w.push(secondsOf(part.fromMs));
        w.push(secondsOf(part.toMs));
        j["window_seconds"] = w;
        j["start_bpm"] = std::round(part.startBpm * 1000.0) / 1000.0;
        j["notes"] = static_cast<std::uint64_t>(part.notes);
        return j;
    };
    Json j = Json::object();
    j["schema"] = kTransitionSchema;
    j["from"] = partJson(p.from);
    j["to"] = partJson(p.to);
    j["gap_seconds"] = secondsOf(gapMs);
    j["second_part_starts_at"] = secondsOf(p.secondStartsMs);
    Json ch = Json::array();
    for (const auto& c : p.channels) {
        Json o = Json::object();
        o["track"] = c.track;
        o["channel"] = c.channel;
        o["program"] = c.program;
        o["program_resent"] = c.programResent;
        ch.push(o);
    }
    j["channels"] = ch;
    j["sounds"] = "a preview: the song's programs in the MIDI file, the built-in sounds in the WAV";
    return j;
}

}  // namespace mg::album
