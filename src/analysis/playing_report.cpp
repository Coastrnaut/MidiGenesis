// MG-3056: see include/midigenesis/analysis/playing_report.h.
#include "midigenesis/analysis/playing_report.h"

#include <algorithm>
#include <cmath>

namespace mg::analysis {

namespace {

// Conventions, not measured with listeners.
constexpr double kRestBeats = 1.0;       // silence this long is a rest
constexpr double kShortRestBeats = 0.5;  // and from here on, when it is also longer than the note before it
constexpr double kShortGate = 0.5;       // a note below this share of its place is clearly shortened
constexpr double kTiedGate = 1.0;
constexpr double kTogetherQuarters = 1.0 / 16;  // starts this close are one chord, so a strummed chord stays a chord
constexpr int kPedalController = 64;
constexpr int kPedalDown = 64;

struct Span {
    Tick from = 0, to = 0;
    int pitch = 0;
    Tick length() const { return to - from; }
};

// The notes of the range, cut at its edges, in order of their start.
std::vector<Span> soundingNotes(const Track& track, const Span& range) {
    std::vector<Span> notes;
    for (const auto& n : track.notes) {
        const Span cut{std::max(n.start, range.from), std::min(n.end(), range.to), n.pitch};
        if (cut.length() > 0) notes.push_back(cut);
    }
    std::stable_sort(notes.begin(), notes.end(), [](const Span& a, const Span& b) { return a.from < b.from; });
    return notes;
}

// The times the pedal is down, over the whole song.
std::vector<Span> pedalTimes(const Track& track, Tick songEnd) {
    std::vector<ControlEvent> events;
    for (const auto& c : track.controls)
        if (c.type == ControlType::ControlChange && c.a == kPedalController) events.push_back(c);
    std::stable_sort(events.begin(), events.end(), [](const ControlEvent& a, const ControlEvent& b) { return a.tick < b.tick; });
    std::vector<Span> out;
    bool down = false;
    for (const auto& e : events) {
        const bool now = e.b >= kPedalDown;
        if (now && !down) out.push_back({e.tick, songEnd, 0});
        if (!now && down) out.back().to = e.tick;
        down = now;
    }
    return out;
}

// MG-3378: the end of the last note that has ended by `at`, over the whole track.
std::optional<Tick> lastNoteEnd(const Track& track, Tick at) {
    std::optional<Tick> last;
    for (const auto& n : track.notes)
        if (n.duration > 0 && n.end() <= at && (!last || n.end() > *last)) last = n.end();
    return last;
}

double secondsBetween(const Composition& song, Tick from, Tick to) {
    return to > from ? song.timeMap.tickToSeconds(to) - song.timeMap.tickToSeconds(from) : 0.0;
}

Tick sharedTime(const std::vector<Span>& times, const Span& with) {
    Tick sum = 0;
    for (const auto& t : times) sum += std::max<Tick>(0, std::min(t.to, with.to) - std::max(t.from, with.from));
    return sum;
}

double beatsAt(const Composition& song, Tick at, Tick length) {
    const Tick beat = song.timeMap.ticksPerBeat(song.timeMap.tickToBar(at).bar);
    return beat > 0 ? static_cast<double>(length) / static_cast<double>(beat) : 0.0;
}

// MG-2999: one gate for each start, taken from the longest note that starts there; the last start has none.
void countGates(const std::vector<Span>& notes, Tick together, PlayingTrack& out) {
    std::vector<double> gates;
    for (std::size_t i = 0; i < notes.size();) {
        Tick longest = 0;
        std::size_t next = i;
        for (; next < notes.size() && notes[next].from - notes[i].from <= together; ++next) longest = std::max(longest, notes[next].length());
        if (next == notes.size()) break;
        gates.push_back(static_cast<double>(longest) / static_cast<double>(notes[next].from - notes[i].from));
        i = next;
    }
    if (gates.empty()) return;
    std::sort(gates.begin(), gates.end());
    const std::size_t half = gates.size() / 2;
    const double middle = gates.size() % 2 == 1 ? gates[half] : (gates[half - 1] + gates[half]) / 2;
    out.gate = PlayingGate{gates.front(), middle, gates.back()};
    for (const double g : gates)
        if (g < kShortGate) ++out.shortGates;
}

// MG-2999: notes that still sound when a later note starts. Notes that start together are a chord and do not count.
void countOverlaps(const std::vector<Span>& notes, Tick together, PlayingTrack& out) {
    for (std::size_t i = 0; i < notes.size(); ++i) {
        bool any = false, samePitch = false;
        for (std::size_t k = i + 1; k < notes.size() && notes[k].from < notes[i].to; ++k) {
            if (notes[k].from - notes[i].from <= together) continue;
            any = true;
            samePitch = samePitch || notes[k].pitch == notes[i].pitch;
        }
        if (any) ++out.overlaps;
        if (samePitch) ++out.samePitchOverlaps;
    }
}

PlayingTrack measure(const Composition& song, const Track& track, const Span& range) {
    PlayingTrack out;
    out.track = track.name;
    out.role = roleName(track.role);
    const std::vector<Span> notes = soundingNotes(track, range);
    const std::vector<Span> pedal = pedalTimes(track, range.to);
    out.notes = static_cast<int>(notes.size());

    Tick held = 0, shortened = 0, rest = 0;
    // MG-3378: beats and seconds of every gap (no note sounds by its written length) and of the part of it in which the
    // pedal, down since the last note ended, still holds that note.
    double gapBeats = 0, gapSeconds = 0;
    std::optional<Tick> lastEnd = lastNoteEnd(track, range.from);
    const auto addGap = [&](const Span& gap) {
        gapBeats += beatsBetween(song, gap.from, gap.to);
        gapSeconds += secondsBetween(song, gap.from, gap.to);
        for (const auto& p : pedal) {
            if (!lastEnd || p.from > *lastEnd || p.to <= gap.from) continue;
            const Tick to = std::min(p.to, gap.to);
            out.pedalSustainedBeats += beatsBetween(song, gap.from, to);
            out.pedalSustainedSeconds += secondsBetween(song, gap.from, to);
        }
    };
    const auto addRest = [&](const Span& gap) {
        addGap(gap);
        const Tick underPedal = sharedTime(pedal, gap), silent = gap.length() - underPedal;
        held += underPedal;
        rest += silent;
        if (silent <= 0) return;
        ++out.rests;
        out.longestRestBeats = std::max(out.longestRestBeats, beatsAt(song, gap.from, silent));
    };

    Tick soundsUntil = range.from;  // the end of the note that sounds longest so far
    Tick lengthBefore = 0;          // the length of that note
    for (const auto& note : notes) {
        const Span gap{soundsUntil, note.from, 0};
        if (gap.length() > 0) {
            const double beats = beatsAt(song, gap.from, gap.length());
            const bool beforeFirst = lengthBefore == 0;
            if (beforeFirst || beats >= kRestBeats || (beats >= kShortRestBeats && gap.length() > lengthBefore)) {
                addRest(gap);
            } else {
                addGap(gap);
                const Tick underPedal = sharedTime(pedal, gap);
                held += underPedal;
                shortened += gap.length() - underPedal;
                if (underPedal < gap.length()) ++out.shortenedNotes;
            }
        }
        if (note.to > soundsUntil) {
            soundsUntil = note.to;
            lastEnd = note.to;
            lengthBefore = note.length();
        }
    }
    if (soundsUntil < range.to) addRest({soundsUntil, range.to, 0});

    const auto all = static_cast<double>(range.length());
    for (const auto& p : pedal)
        if (sharedTime({p}, range) > 0) ++out.pedalPresses;
    out.pedalShare = static_cast<double>(sharedTime(pedal, range)) / all;
    const Tick together = static_cast<Tick>(std::floor(song.timeMap.ppq() * kTogetherQuarters));
    countGates(notes, together, out);
    countOverlaps(notes, together, out);
    out.pedalHeld = static_cast<double>(held) / all;
    out.shortened = static_cast<double>(shortened) / all;
    out.rest = static_cast<double>(rest) / all;
    out.sounding = static_cast<double>(range.length() - held - shortened - rest) / all;
    // MG-3378: the note time is what the gaps leave of the range.
    out.noteBeats = std::max(0.0, beatsBetween(song, range.from, range.to) - gapBeats);
    out.noteSeconds = std::max(0.0, secondsBetween(song, range.from, range.to) - gapSeconds);
    return out;
}

std::string percent(double share) { return std::to_string(static_cast<int>(std::lround(100.0 * share))) + "%"; }

// MG-3378: a number of beats with at most two decimals, without trailing zeros.
std::string beatsText(double beats) {
    std::string s = std::to_string(std::round(beats * 100.0) / 100.0);
    s.erase(s.find_last_not_of('0') + 1);
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}

}  // namespace

PlayingReport playingReport(const Composition& song, const PlayingScope& scope) {
    PlayingReport out;
    const Tick end = song.endTick();
    const Span range{std::max<Tick>(0, scope.from), scope.to < 0 ? end : std::min(scope.to, end), 0};
    if (range.length() <= 0) return out;
    out.arrangementBeats = beatsBetween(song, range.from, range.to);  // MG-3378
    out.arrangementSeconds = secondsBetween(song, range.from, range.to);
    for (std::size_t i = 0; i < song.tracks.size(); ++i) {
        if (scope.track >= 0 && static_cast<std::size_t>(scope.track) != i) continue;
        const Track& track = song.tracks[i];
        if (track.role == TrackRole::Drums || track.role == TrackRole::Percussion || track.channel == kPercussionChannel) out.leftOut.push_back(track.name);
        else out.tracks.push_back(measure(song, track, range));
    }
    return out;
}

Json playingReportToJson(const PlayingReport& report) {
    Json j = Json::object();
    j["about"] = Json("For each pitched track: sounding, pedal_held, shortened and rest are shares of the time and add up to 1. shortened is the "
                      "silence after a short note, up to the next start. gate is the length of a note divided by the distance to the next "
                      "start. overlaps counts notes that still sound when a later one starts. note_beats (the time a note sounds by its written length), "
                      "pedal_sustained_beats (how long the pedal, already down when the last note ended, still holds it) and "
                      "arrangement_beats (the scope's length) are reported apart and never summed. Beats are counted in the written beat of each bar; "
                      "the shares count ticks, so with a change of metre the two need not agree.");
    j["arrangement_beats"] = Json(report.arrangementBeats);  // MG-3378
    j["arrangement_seconds"] = Json(report.arrangementSeconds);
    Json tracks = Json::array();
    for (const auto& t : report.tracks) {
        Json o = Json::object();
        o["track"] = Json(t.track);
        o["role"] = Json(t.role);
        o["notes"] = Json(t.notes);
        o["sounding"] = Json(t.sounding);
        o["pedal_held"] = Json(t.pedalHeld);
        o["shortened"] = Json(t.shortened);
        o["rest"] = Json(t.rest);
        o["rests"] = Json(t.rests);
        o["shortened_notes"] = Json(t.shortenedNotes);
        o["longest_rest_beats"] = Json(t.longestRestBeats);
        o["pedal_presses"] = Json(t.pedalPresses);
        o["pedal_share"] = Json(t.pedalShare);
        if (t.gate) {
            Json gate = Json::object();
            gate["lowest"] = Json(t.gate->lowest);
            gate["middle"] = Json(t.gate->middle);
            gate["highest"] = Json(t.gate->highest);
            o["gate"] = gate;
        }
        o["short_gates"] = Json(t.shortGates);
        o["overlaps"] = Json(t.overlaps);
        o["same_pitch_overlaps"] = Json(t.samePitchOverlaps);
        o["note_beats"] = Json(t.noteBeats);  // MG-3378
        o["note_seconds"] = Json(t.noteSeconds);
        o["pedal_sustained_beats"] = Json(t.pedalSustainedBeats);
        o["pedal_sustained_seconds"] = Json(t.pedalSustainedSeconds);
        tracks.push(o);
    }
    j["tracks"] = tracks;
    Json left = Json::array();
    for (const auto& name : report.leftOut) left.push(Json(name));
    j["left_out"] = left;
    Json bounds = Json::object();
    bounds["rest_from_beats"] = Json(kRestBeats);
    bounds["short_rest_from_beats"] = Json(kShortRestBeats);
    bounds["pedal_down_from"] = Json(kPedalDown);
    bounds["short_gate_below"] = Json(kShortGate);
    bounds["tied_gate"] = Json(kTiedGate);
    bounds["together_within_quarters"] = Json(kTogetherQuarters);
    bounds["kind"] = Json("convention, not measured");
    j["bounds"] = bounds;
    return j;
}

std::string playingReportText(const PlayingReport& report) {
    if (report.empty()) return {};
    std::string out;
    for (const auto& t : report.tracks) {
        out += t.track + ": sounds " + percent(t.sounding) + ", rests " + percent(t.rest) + ", shortened notes " + percent(t.shortened);
        if (t.pedalHeld > 0) out += ", held by the pedal " + percent(t.pedalHeld);
        out += ".";
        if (t.gate)
            out += " Notes fill " + percent(t.gate->middle) + " of their place (" + percent(t.gate->lowest) + " to " + percent(t.gate->highest) + "), " +
                   std::to_string(t.shortGates) + " less than half.";
        out += " Overlaps: " + std::to_string(t.overlaps) + " (same pitch: " + std::to_string(t.samePitchOverlaps) + "). Pedal: " +
               std::to_string(t.pedalPresses) + " times, " + percent(t.pedalShare) + " of the time.";
        out += " Durations: notes sound " + beatsText(t.noteBeats) + " beats, the pedal holds " + beatsText(t.pedalSustainedBeats) +
               " more; the arrangement is " + beatsText(report.arrangementBeats) + " beats.\n";  // MG-3378
    }
    if (!report.leftOut.empty()) {
        out += "Left out (drums): ";
        for (std::size_t i = 0; i < report.leftOut.size(); ++i) out += (i == 0 ? "" : ", ") + report.leftOut[i];
        out += ".\n";
    }
    return out + "Silence of a beat or more is a rest, from half a beat on when it is longer than the note before it. "
                 "The place of a note ends where the next one starts: 100% is tied, more overlaps. The pedal is down from controller value 64. "
                 "Conventions, not a judgement.";
}

double beatsBetween(const Composition& song, Tick from, Tick to) {
    double beats = 0;
    for (Tick t = std::max<Tick>(0, from); t < to;) {
        const int bar = song.timeMap.tickToBar(t).bar;
        const Tick barEnd = song.timeMap.barToTick(bar + 1);
        const Tick end = barEnd > t ? std::min(to, barEnd) : to;
        const Tick beat = song.timeMap.ticksPerBeat(bar);
        if (beat > 0) beats += static_cast<double>(end - t) / static_cast<double>(beat);
        t = end;
    }
    return beats;
}

double pedalSustainedBeatsFrom(const Composition& song, const Track& track, Tick at) {
    const Tick end = song.endTick();
    for (const auto& p : pedalTimes(track, end))
        if (p.from <= at && at < p.to) return beatsBetween(song, at, std::min(p.to, end));
    return 0.0;
}

}  // namespace mg::analysis
