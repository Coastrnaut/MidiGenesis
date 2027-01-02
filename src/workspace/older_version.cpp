#include "midigenesis/workspace/older_version.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/core/text.h"
#include "midigenesis/workspace/merge_conflicts.h"

namespace mg::ws {

namespace {

using Sound = std::tuple<StableId, int, Tick, Tick, int>;  // track, pitch, start, length, loudness
using Sounds = std::map<Sound, int>;                       // how often

Sound soundOf(const Track& track, const Note& n) { return {track.id, n.pitch, n.start, n.duration, n.velocity}; }

Sounds soundsOf(const Composition& song) {
    Sounds out;
    for (const Track& track : song.tracks)
        for (const Note& n : track.notes) ++out[soundOf(track, n)];
    return out;
}

int count(const Sounds& sounds, const Sound& sound) {
    const auto it = sounds.find(sound);
    return it == sounds.end() ? 0 : it->second;
}

}  // namespace


bool sameNotes(const Composition& a, const Composition& b) { return soundsOf(a) == soundsOf(b); }

bool hasNoneOfTheChanges(const Composition& older, const Composition& now, const Composition& draft) {
    const Sounds before = soundsOf(older), current = soundsOf(now), made = soundsOf(draft);
    if (before == current) return false;
    for (const auto& [sound, n] : current) {
        const int had = count(before, sound);
        if (n <= had) continue;
        if (count(made, sound) > had) return false;  // the draft keeps a newer note
    }
    bool shared = false;
    for (const auto& [sound, n] : before) {
        const int has = count(made, sound);
        if (n > count(current, sound) && has < n) return false;  // a note that the song lost since is not back
        shared = shared || has > 0;
    }
    return shared;
}

std::vector<NotesGone> newerNotesGone(const Composition& older, const Composition& now, const Composition& after) {
    const Sounds before = soundsOf(older), left = soundsOf(after);
    Sounds seen;
    std::vector<NotesGone> out;
    for (const Track& track : now.tracks) {
        NotesGone part{track.id, track.name, {}, 0};
        std::set<int> bars;
        for (const Note& n : track.notes) {
            const Sound sound = soundOf(track, n);
            if (++seen[sound] <= std::max(count(before, sound), count(left, sound))) continue;
            ++part.notes;
            bars.insert(now.timeMap.tickToBar(n.start).bar + 1);
        }
        if (!part.notes) continue;
        part.bars.assign(bars.begin(), bars.end());
        out.push_back(std::move(part));
    }
    return out;
}

std::string describeNotesGone(const std::vector<NotesGone>& parts) {
    std::string out;
    for (const NotesGone& p : parts) {
        std::string bars;
        for (const std::string& range : barRanges(p.bars)) bars += (bars.empty() ? "" : ", ") + range;
        out += (out.empty() ? "" : "; ") + text::oneLine(p.trackName) + (p.bars.size() > 1 ? ", bars " : ", bar ") + bars + " (" +
               std::to_string(p.notes) + (p.notes == 1 ? " note)" : " notes)");
    }
    return out;
}

Json notesGoneJson(const std::vector<NotesGone>& parts) {
    Json out = Json::array();
    for (const NotesGone& p : parts) {
        Json j = Json::object(), bars = Json::array();
        for (const int b : p.bars) bars.push(Json(b));
        j["track"] = Json(static_cast<std::int64_t>(p.track));
        j["track_name"] = Json(p.trackName);
        j["bars"] = bars;
        j["notes"] = Json(p.notes);
        out.push(j);
    }
    return out;
}

}  // namespace mg::ws
