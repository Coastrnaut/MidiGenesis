// MG-1565: voice-leading finding -> note pair. Qt-free.
#include "midigenesis/pianoroll/finding_pair.h"

#include <cmath>
#include <tuple>

namespace mg::roll {

namespace {
std::string beatText(double beat) {
    const double r = std::round(beat * 100.0) / 100.0;
    std::string s = std::to_string(r);
    s.erase(s.find_last_not_of('0') + 1);
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}
std::string where(const theory::Finding& f) { return "bar " + std::to_string(f.bar) + " beat " + beatText(f.beat); }
Error err(const char* code, std::string msg) { return Error{code, std::move(msg)}; }
}  // namespace

std::string describeFinding(const theory::Finding& f) {
    std::string s = f.ruleId;
    if (f.subtype && !f.subtype->empty()) s += "/" + *f.subtype;
    s += ", " + where(f) + ":";
    for (std::size_t i = 0; i < f.voices.size(); ++i) s += (i == 0 ? " " : " and ") + f.voices[i];
    return s;
}

Result<std::vector<NoteTarget>> findingNotePair(const Composition& song, const theory::Finding& f) {
    if (f.tracks.size() != 2 || f.tracks[0] == f.tracks[1])
        return err("pianoroll.finding_not_pair", "The finding at " + where(f) + " does not name two voices.");
    std::vector<NoteTarget> out;
    for (std::size_t v = 0; v < 2; ++v) {
        const int index = f.tracks[v];
        if (index < 0 || static_cast<std::size_t>(index) >= song.tracks.size())
            return err("pianoroll.finding_track_missing", "The finding at " + where(f) + " names a track that is no longer in the song.");
        const Track& tr = song.tracks[static_cast<std::size_t>(index)];
        const Note* best = nullptr;
        bool bestStarts = false;
        for (const Note& n : tr.notes) {
            const bool starts = n.start == f.tick;
            const bool sounds = n.start < f.tick && f.tick < n.end();
            if (!starts && !sounds) continue;
            const auto key = [](const Note* x, bool s) { return std::make_tuple(s ? 0 : 1, x->pitch, x->id); };
            if (!best || key(&n, starts) < key(best, bestStarts)) {
                best = &n;
                bestStarts = starts;
            }
        }
        const std::string voice = v < f.voices.size() ? f.voices[v] : tr.name;
        if (!best)
            return err("pianoroll.finding_note_missing", "The notes of the finding at " + where(f) + " are no longer in the song (" + voice + " has no note there).");
        out.push_back({best->id, tr.id});
    }
    return out;
}

}  // namespace mg::roll
