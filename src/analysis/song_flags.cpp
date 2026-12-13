// MG-1982: see include/midigenesis/analysis/song_flags.h.
#include "midigenesis/analysis/song_flags.h"

#include <algorithm>
#include <set>

#include "midigenesis/mgl/diagnostic.h"

namespace mg::analysis {

namespace {

bool isDrumRole(const Track& t) { return t.role == TrackRole::Drums || t.role == TrackRole::Percussion; }

// On the General MIDI drum channel a note number names a sound, not a pitch.
bool isPitched(const Track& t) { return !isDrumRole(t) && t.channel != kPercussionChannel; }
bool isTunedDrum(const Track& t) { return isDrumRole(t) && t.channel != kPercussionChannel; }

// A name may come from an imported file, and the flags reach the AI as data: it stays short and on one line.
std::string shownName(const std::string& name) { return mgl::sanitizeText(name, 64); }

std::size_t noteCount(const Composition& song) {
    std::size_t n = 0;
    for (const auto& t : song.tracks) n += t.notes.size();
    return n;
}

SongFlag noNotes(const Composition& song) {
    std::string why;
    if (song.sections.empty()) why = "there is no section";
    else if (song.tracks.empty()) why = "there is no track";
    else if (song.tracks.size() == 1) why = "its one track plays no note";
    else why = "none of its " + std::to_string(song.tracks.size()) + " tracks plays a note";
    return {kFlagNoNotes, true, "the song has no notes: " + why, "", "", 0};
}

void addEmptySections(const Composition& song, std::vector<SongFlag>& out) {
    std::size_t total = 0;
    for (const auto& s : song.sections) {
        const Tick from = song.timeMap.barToTick(s.startBar);
        const Tick to = song.timeMap.barToTick(s.startBar + s.bars);
        bool sounds = false;
        for (const auto& t : song.tracks) {
            sounds = std::any_of(t.notes.begin(), t.notes.end(),
                                 [&](const Note& n) { return n.start < to && (n.start >= from || n.end() > from); });
            if (sounds) break;
        }
        if (sounds) continue;
        if (++total <= kMaxFlagsPerCode)
            out.push_back({kFlagEmptySection, true, "section " + shownName(s.label) + " has no notes", shownName(s.label), "", s.startBar + 1});
    }
    if (total > kMaxFlagsPerCode) out.back().message += "; " + std::to_string(total) + " sections in all have no notes";
}

void addOnePitchClass(const Composition& song, std::vector<SongFlag>& out) {
    bool repeats = false;
    std::size_t tracks = 0;
    for (const auto& t : song.tracks) {
        if (!isPitched(t) || t.notes.empty()) continue;
        ++tracks;
        const int first = t.notes.front().pitch % 12;
        for (const auto& n : t.notes)
            if (n.pitch % 12 != first) return;  // one ordinary track is enough
        repeats = repeats || t.notes.size() > 1;
    }
    if (tracks == 0 || !repeats) return;
    out.push_back({kFlagOnePitchClass, true, "every pitched track repeats one pitch class", "", "", 0});
}

// Semitones from a tone to its harmonics 1 to 8.
bool onHarmonic(int semitones) {
    for (int h : {0, 12, 19, 24, 28, 31, 34, 36})
        if (semitones == h) return true;
    return false;
}

void addDrumOnBass(const Composition& song, std::vector<SongFlag>& out) {
    std::vector<Note> bass;
    for (const auto& t : song.tracks)
        if (t.role == TrackRole::Bass && isPitched(t)) bass.insert(bass.end(), t.notes.begin(), t.notes.end());
    if (bass.empty()) return;
    std::stable_sort(bass.begin(), bass.end(), [](const Note& a, const Note& b) {
        if (a.start != b.start) return a.start < b.start;
        return a.pitch < b.pitch;
    });
    Tick longest = 0;
    for (const auto& n : bass) longest = std::max(longest, n.duration);

    std::size_t total = 0;
    for (const auto& t : song.tracks) {
        if (!isTunedDrum(t)) continue;
        std::set<std::pair<int, int>> seen;  // bar, semitones: one flag for each bar and interval of the track
        for (const auto& drum : t.notes) {
            auto it = std::lower_bound(bass.begin(), bass.end(), drum.start - longest, [](const Note& n, Tick at) { return n.start < at; });
            for (; it != bass.end() && it->start < std::max(drum.end(), drum.start + 1); ++it) {
                const int semitones = drum.pitch - it->pitch;
                if (it->end() <= drum.start || !onHarmonic(semitones)) continue;
                const int bar = song.timeMap.tickToBar(drum.start).bar + 1;
                if (!seen.insert({bar, semitones}).second) continue;
                if (++total > kMaxFlagsPerCode) continue;
                out.push_back({kFlagDrumOnBass, false,
                               "bar " + std::to_string(bar) + ": the tuned drum track " + shownName(t.name) + " sounds " +
                                   (semitones == 0 ? std::string("on the bass note") : std::to_string(semitones) + " semitones above the bass note, on one of its harmonics") +
                                   "; tune it to another note or move it",
                               "", shownName(t.name), bar});
            }
        }
    }
    if (total > kMaxFlagsPerCode) out.back().message += "; " + std::to_string(total) + " such places in all";
}

}  // namespace

std::vector<SongFlag> songFlags(const Composition& song) {
    std::vector<SongFlag> out;
    if (noteCount(song) == 0) {
        out.push_back(noNotes(song));
        return out;
    }
    addEmptySections(song, out);
    addOnePitchClass(song, out);
    addDrumOnBass(song, out);
    return out;
}

bool countsApart(const std::vector<SongFlag>& flags) {
    return std::any_of(flags.begin(), flags.end(), [](const SongFlag& f) { return f.countsApart; });
}

std::string songFlagsText(const std::vector<SongFlag>& flags) {
    std::string s;
    for (const auto& f : flags) s += (s.empty() ? "" : "; ") + f.code + ": " + f.message;
    return s;
}

Json songFlagsJson(const std::vector<SongFlag>& flags) {
    Json list = Json::array();
    for (const auto& f : flags) {
        Json o = Json::object();
        o["code"] = Json(f.code);
        o["counts_apart"] = Json(f.countsApart);
        o["message"] = Json(f.message);
        if (!f.section.empty()) o["section"] = Json(f.section);
        if (!f.track.empty()) o["track"] = Json(f.track);
        if (f.bar > 0) o["bar"] = Json(f.bar);
        list.push(o);
    }
    return list;
}

std::vector<SongFlag> songFlagsFromJson(const Json& list) {
    std::vector<SongFlag> out;
    if (!list.isArray()) return out;
    for (const auto& o : list.asArray()) {
        if (!o.isObject() || !o["code"].isString()) continue;
        out.push_back({o["code"].asString(), o["counts_apart"].asBool(), o["message"].asString(), o["section"].asString(), o["track"].asString(),
                       static_cast<int>(o["bar"].asInt())});
    }
    return out;
}

const char* songFlagsSchema() {
    return R"({"type":"array","maxItems":97,"description":"present only when something was found: a song without notes, a section without notes, one pitch class on every pitched track (counts_apart true: not a success), or a tuned drum on the bass note (a hint). No flag is no proof of a good song","items":{"type":"object","additionalProperties":false,
        "required":["code","counts_apart","message"],"properties":{"code":{"type":"string"},"counts_apart":{"type":"boolean"},"message":{"type":"string"},
        "section":{"type":"string"},"track":{"type":"string"},"bar":{"type":"integer","minimum":1}}}})";
}

}  // namespace mg::analysis
