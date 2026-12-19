// MG-1647: see expectancy_explain.h.
#include "midigenesis/analysis/expectancy_explain.h"

#include <algorithm>
#include <cmath>

#include "midigenesis/core/time.h"

namespace mg::analysis {

namespace {

double round6(double v) { return std::round(v * 1e6) / 1e6; }

bool pitched(const Track& t) {
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel && !t.notes.empty();
}

}  // namespace

Result<int> melodyTrack(const Composition& c, std::optional<int> requested) {
    if (requested) {
        const int i = *requested;
        if (i < 0 || i >= static_cast<int>(c.tracks.size()))
            return Result<int>::fail("melody.track", "track " + std::to_string(i) + " does not exist (the song has " +
                                                         std::to_string(c.tracks.size()) + " tracks)");
        if (!pitched(c.tracks[static_cast<std::size_t>(i)]))
            return Result<int>::fail("melody.track", "track " + std::to_string(i) + " has no pitched notes to read a melody from");
        return i;
    }
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (c.tracks[i].role == TrackRole::Lead && pitched(c.tracks[i])) return static_cast<int>(i);
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (pitched(c.tracks[i])) return static_cast<int>(i);
    return Result<int>::fail("melody.track", "the song has no pitched track to read a melody from");
}

std::vector<Note> melodyLine(const Track& t) {
    std::vector<Note> notes = t.notes;
    std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) {
        if (a.start != b.start) return a.start < b.start;
        if (a.pitch != b.pitch) return a.pitch > b.pitch;
        return a.id < b.id;
    });
    std::vector<Note> line;
    for (const Note& n : notes)
        if (line.empty() || line.back().start != n.start) line.push_back(n);
    return line;
}

Result<ExpectancyExplanation> explainExpectancy(const Composition& c, std::optional<int> track) {
    auto ti = melodyTrack(c, track);
    if (!ti) return Result<ExpectancyExplanation>(ti.error());
    const Track& t = c.tracks[static_cast<std::size_t>(ti.value())];
    ExpectancyExplanation e;
    e.track = ti.value();
    e.trackName = t.name;
    const std::vector<Note> line = melodyLine(t);
    e.melodyNotes = line.size();
    for (std::size_t i = 1; i < line.size(); ++i) {
        ExpectancyNoteExplanation n;
        n.index = i;
        n.note = line[i];
        n.inputs.pitchBeforePrevious = i >= 2 ? line[i - 2].pitch : -1;
        n.inputs.previousPitch = line[i - 1].pitch;
        n.inputs.pitch = line[i].pitch;
        n.parts = gen::expect::breakdown(n.inputs);
        e.notes.push_back(n);
    }
    return e;
}

Json expectancyInputsJson(const gen::expect::ExpectancyInputs& in) {
    Json j = Json::object();
    const Json values[3] = {in.pitchBeforePrevious < 0 ? Json() : Json(in.pitchBeforePrevious), Json(in.previousPitch), Json(in.pitch)};
    for (int k = 0; k < 3; ++k) j[gen::expect::kExpectancyInputNames[k]] = values[k];
    return j;
}

Json expectancyExplanationJson(const Composition& c, const ExpectancyExplanation& e) {
    Json j = Json::object();
    j["schema"] = kMelodyExpectancySchema;
    j["track"] = e.track;
    j["track_name"] = e.trackName;
    Json names = Json::array();
    for (const char* n : gen::expect::kExpectancyInputNames) names.push(Json(n));
    j["model_inputs"] = names;
    j["melody_notes"] = static_cast<std::uint64_t>(e.melodyNotes);
    j["scored"] = static_cast<std::uint64_t>(e.notes.size());
    Json notes = Json::array();
    for (const auto& n : e.notes) {
        Json o = Json::object();
        o["index"] = static_cast<std::uint64_t>(n.index);
        o["tick"] = static_cast<std::int64_t>(n.note.start);
        o["position"] = formatPosition(c.timeMap.positionAt(n.note.start));
        o["id"] = static_cast<std::uint64_t>(n.note.id);
        o["pitch"] = n.note.pitch;
        o["inputs"] = expectancyInputsJson(n.inputs);
        Json parts = Json::object();
        parts["proximity"] = round6(n.parts.proximity);
        parts["registral_direction"] = round6(n.parts.registralDirection);
        parts["intervallic_difference"] = round6(n.parts.intervallicDifference);
        parts["registral_return"] = round6(n.parts.registralReturn);
        o["parts"] = parts;
        o["total"] = round6(n.parts.total);
        notes.push(o);
    }
    j["notes"] = notes;
    j["outcome"] = e.notes.empty() ? "too_short" : "explained";
    j["note"] = e.notes.empty() ? "a melody of fewer than two notes has nothing to score; model estimate, not a perceptual measurement"
                                : "MG-225 expectancy model estimate, not a perceptual measurement";
    return j;
}

}  // namespace mg::analysis
