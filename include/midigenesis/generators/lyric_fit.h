// MG-4123: fit marked words to a part's existing notes with the MG-1476 setter and keep them in the song's stored settings
// (midi/lyric_marks.h). No note, chord, section or part setting changes. Qt-free.
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/midi/lyric_marks.h"

namespace mg::gen {

struct LyricFitGroup {
    std::string text;
    bool stressed = false;
    int bar = 1;            // 1-based bar of the first note
    std::size_t notes = 1;  // consecutive note starts
    Tick tick = 0;          // the first note's start
};

struct LyricFit {
    StableId track = 0;
    std::string name;  // the part's name, or its role when it has none
    std::size_t set = 0, leftOut = 0;
    std::size_t stressed = 0, stressedOnStrong = 0;
    std::optional<double> share;  // absent when no set syllable is stressed
    bool stressMarks = false;
    std::vector<LyricFitGroup> groups;
    std::vector<std::string> leftOutText;  // the syllables after the last set one, in typed order
    midi::LyricEntry entry;                // what is stored
    // The report, one line each (contracts/lyric-fit.md):
    //   lyric fit: track <ID> '<name>': <set> syllables set, <left> left out
    //     <text> bar <B> notes <K>[ (stressed)]
    //   stress: <n> of <m> stressed syllables on strong beats | stress: no stress marks were given
    //     | stress: no stressed syllable was set
    //   left out: <t1>, <t2>, ...   (only when any is left out)
    std::vector<std::string> lines() const;
};

// The fit of `text` (marked words: syllables split by '-', a stressed one led by an apostrophe) on part `track`, without
// storing it. Errors: lyric.fit.unknown_track, lyric.fit.no_melody (no note with a length), composer.brief.lyrics (the
// parser's and the setter's errors, more than 4,096 note starts included), lyric.fit.too_large (the entry over 64 KiB).
Result<LyricFit> planLyricFit(const Composition& c, StableId track, std::string_view text);

// planLyricFit, then the entry stored as metadata "lyric.track.<id>" (replacing an earlier one); nothing else changes. On
// an error `c` is unchanged.
Result<LyricFit> fitLyricToTrack(Composition& c, StableId track, std::string_view text);

}  // namespace mg::gen
