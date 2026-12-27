// MG-4123: see the header.
#include "midigenesis/generators/lyric_fit.h"

#include "midigenesis/generators/lyric_prosody.h"

namespace mg::gen {

std::vector<std::string> LyricFit::lines() const {
    std::vector<std::string> out;
    out.push_back("lyric fit: track " + std::to_string(track) + " '" + name + "': " + std::to_string(set) + " syllables set, " +
                  std::to_string(leftOut) + " left out");
    for (const auto& g : groups)
        out.push_back("  " + g.text + " bar " + std::to_string(g.bar) + " notes " + std::to_string(g.notes) + (g.stressed ? " (stressed)" : ""));
    if (!stressMarks)
        out.push_back("stress: no stress marks were given");
    else if (stressed == 0)
        out.push_back("stress: no stressed syllable was set");
    else
        out.push_back("stress: " + std::to_string(stressedOnStrong) + " of " + std::to_string(stressed) + " stressed syllables on strong beats");
    if (!leftOutText.empty()) {
        std::string s = "left out: ";
        for (std::size_t i = 0; i < leftOutText.size(); ++i) s += (i ? ", " : "") + leftOutText[i];
        out.push_back(s);
    }
    return out;
}

Result<LyricFit> planLyricFit(const Composition& c, StableId track, std::string_view text) {
    const Track* t = nullptr;
    for (const auto& tr : c.tracks)
        if (tr.id == track) t = &tr;
    if (!t) return Result<LyricFit>::fail("lyric.fit.unknown_track", "there is no part with id " + std::to_string(track));
    bool anyNote = false;
    for (const Note& n : t->notes) anyNote = anyNote || n.duration > 0;
    if (!anyNote) return Result<LyricFit>::fail("lyric.fit.no_melody", "this part has no melody to fit");
    auto lyric = parseLyric(text);
    if (!lyric.ok()) return Result<LyricFit>(lyric.error());
    auto setting = setLyricOnMelody(lyric.value(), c.timeMap, t->notes);
    if (!setting.ok()) return Result<LyricFit>(setting.error());
    const LyricSetting& s = setting.value();
    LyricFit fit;
    fit.track = track;
    fit.name = t->name.empty() ? roleName(t->role) : t->name;
    fit.set = s.set;
    fit.leftOut = s.leftOut;
    fit.stressed = s.stressed;
    fit.stressedOnStrong = s.stressedOnStrong;
    fit.share = s.share;
    fit.stressMarks = s.stressMarks;
    fit.entry.words = std::string(text);
    for (const auto& g : s.groups) {
        LyricFitGroup fg;
        fg.text = g.text;
        fg.stressed = g.stressed;
        fg.bar = c.timeMap.tickToBar(g.startTick).bar + 1;
        fg.notes = g.noteCount;
        fg.tick = g.startTick;
        fit.groups.push_back(fg);
        fit.entry.events.emplace_back(g.startTick, g.text);
    }
    std::size_t index = 0;
    for (const auto& line : lyric.value().lines)
        for (const auto& sy : line.syllables)
            if (index++ >= s.set) fit.leftOutText.push_back(sy.text);
    if (!midi::encodeLyricEntry(fit.entry))
        return Result<LyricFit>::fail("lyric.fit.too_large", "the fitted words are over 64 KiB once stored");
    return fit;
}

Result<LyricFit> fitLyricToTrack(Composition& c, StableId track, std::string_view text) {
    auto fit = planLyricFit(c, track, text);
    if (!fit.ok()) return fit;
    c.metadata[midi::lyricEntryKey(track)] = *midi::encodeLyricEntry(fit.value().entry);
    return fit;
}

}  // namespace mg::gen
