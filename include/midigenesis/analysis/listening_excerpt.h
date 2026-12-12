#pragma once
// MG-1140 (Round 8, b5 section 4): listening-excerpt start and the section at the start bar. Qt-free, no I/O.
//   Song length L = time of the latest note-off through the tempo map (not trailing events or a renderer tail).
//   Start: bar 1 when L < 60.0 s, else the first bar line at or after 0.30 L (compared exactly, so a bar line at
//   exactly 30% is taken). S = seconds of that bar line; start_fraction = S / L (0 for a bar-1 start).
//   Section: the song's own section map (SMF markers imported by MG-830): the section with startBar <= k <
//   startBar + bars, the largest startBar when several match; status in_section, before_first or no_sections
//   (after_last only for a hand-made map that ends before k). Labels are cut to 64 bytes at a UTF-8 boundary.
#include <cstddef>
#include <string>

#include "midigenesis/core/score.h"

namespace mg::analysis::listen {

inline constexpr double kShortSongSeconds = 60.0;
inline constexpr std::size_t kSectionLabelMaxBytes = 64;

struct ExcerptStart {
    double lengthSeconds = 0.0;  // L
    bool noNotes = false;
    int startBar = 1;            // 1-based
    int startBarIndex = 0;       // 0-based k
    Tick startTick = 0;
    double startSeconds = 0.0;   // S
    double startFraction = 0.0;  // S / L, 0 for bar-1 starts (the key rounds it to 4 decimals)
};
ExcerptStart excerptStart(const Composition& c);

struct SectionAtStart {
    std::string status = "no_sections";  // in_section | before_first | no_sections | after_last
    std::string label;                   // at most 64 bytes
    bool labelTruncated = false;
    std::string type;
    int index = 0;                       // 1-based position in the map (sorted by startBar); 0 when none
    int count = 0;                       // sections in the map
};
SectionAtStart sectionAtBar(const Composition& c, int barIndex0);

// UTF-8 text cut to at most maxBytes without splitting a character; truncated set when anything was cut.
std::string cutUtf8(const std::string& s, std::size_t maxBytes, bool& truncated);

}  // namespace mg::analysis::listen
