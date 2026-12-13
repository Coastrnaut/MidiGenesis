// MG-3056: see include/midigenesis/analysis/playing_report.h.
#include "midigenesis/analysis/playing_report.h"

#include <algorithm>
#include <cmath>

namespace mg::analysis {

namespace {

// Conventions, not measured with listeners.
constexpr double kRestBeats = 1.0;       // silence this long is a rest
constexpr double kShortRestBeats = 0.5;  // and from here on, when it is also longer than the note before it
constexpr int kPedalController = 64;
constexpr int kPedalDown = 64;

struct Span {
    Tick from = 0, to = 0;
    Tick length() const { return to - from; }
};

// The notes of the range, cut at its edges, in order of their start.
std::vector<Span> soundingNotes(const Track& track, const Span& range) {
    std::vector<Span> notes;
    for (const auto& n : track.notes) {
        const Span cut{std::max(n.start, range.from), std::min(n.end(), range.to)};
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
        if (now && !down) out.push_back({e.tick, songEnd});
        if (!now && down) out.back().to = e.tick;
        down = now;
    }
    return out;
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

PlayingTrack measure(const Composition& song, const Track& track, const Span& range) {
    PlayingTrack out;
    out.track = track.name;
    out.role = roleName(track.role);
    const std::vector<Span> notes = soundingNotes(track, range);
    const std::vector<Span> pedal = pedalTimes(track, range.to);
    out.notes = static_cast<int>(notes.size());

    Tick held = 0, shortened = 0, rest = 0;
    const auto addRest = [&](const Span& gap) {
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
        const Span gap{soundsUntil, note.from};
        if (gap.length() > 0) {
            const double beats = beatsAt(song, gap.from, gap.length());
            const bool beforeFirst = lengthBefore == 0;
            if (beforeFirst || beats >= kRestBeats || (beats >= kShortRestBeats && gap.length() > lengthBefore)) {
                addRest(gap);
            } else {
                const Tick underPedal = sharedTime(pedal, gap);
                held += underPedal;
                shortened += gap.length() - underPedal;
                if (underPedal < gap.length()) ++out.shortenedNotes;
            }
        }
        if (note.to > soundsUntil) {
            soundsUntil = note.to;
            lengthBefore = note.length();
        }
    }
    if (soundsUntil < range.to) addRest({soundsUntil, range.to});

    const auto all = static_cast<double>(range.length());
    out.pedalHeld = static_cast<double>(held) / all;
    out.shortened = static_cast<double>(shortened) / all;
    out.rest = static_cast<double>(rest) / all;
    out.sounding = static_cast<double>(range.length() - held - shortened - rest) / all;
    return out;
}

std::string percent(double share) { return std::to_string(static_cast<int>(std::lround(100.0 * share))) + "%"; }

}  // namespace

PlayingReport playingReport(const Composition& song, const PlayingScope& scope) {
    PlayingReport out;
    const Tick end = song.endTick();
    const Span range{std::max<Tick>(0, scope.from), scope.to < 0 ? end : std::min(scope.to, end)};
    if (range.length() <= 0) return out;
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
        out += ".\n";
    }
    if (!report.leftOut.empty()) {
        out += "Left out (drums): ";
        for (std::size_t i = 0; i < report.leftOut.size(); ++i) out += (i == 0 ? "" : ", ") + report.leftOut[i];
        out += ".\n";
    }
    return out + "Silence of a beat or more is a rest, from half a beat on when it is longer than the note before it. A convention, not a judgement.";
}

}  // namespace mg::analysis
