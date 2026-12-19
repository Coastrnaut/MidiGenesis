#pragma once
// MG-1613 lyric prosody (contract: specs/1613-mg-1613-song-workspace-musician-create-part-1-of-2-part-6/contracts/
// lyric-prosody.md). The syllable split and the stress marks come from the brief, never from automatic detection:
// "-" splits syllables, spaces split words, "/" or a new line splits lines, and a leading apostrophe marks a stressed
// syllable ("'ev-ery 'night"; an apostrophe inside a syllable, as in "don't", is text). placeLyric gives exactly one
// note per syllable on an eighth-note grid: a stressed syllable on the first strong slot at or after the cursor, an
// unstressed one on the first weak slot, each line starting in a new bar. Strong slots: 4/4 eighths 1 and 5 (beats 1
// and 3), 6/8 eighths 1 and 4, 12/8 eighths 1 and 7, every other metre eighth 1 (beat 1). Pitches keep the composed lead
// note sounding at the onset, else the chord tone nearest to the previous pitch. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::gen {

inline constexpr std::size_t kMaxLyricBytes = 4096;
inline constexpr std::size_t kMaxLyricSyllables = 512;
inline constexpr std::size_t kMaxSyllableBytes = 64;
inline constexpr int kStressedVelocity = 96;
inline constexpr int kUnstressedVelocity = 80;

struct LyricSyllable {
    std::string text;  // 1..64 bytes, without the stress mark
    bool stressed = false;
    bool operator==(const LyricSyllable&) const = default;
};
struct LyricLine {
    std::vector<LyricSyllable> syllables;
    bool operator==(const LyricLine&) const = default;
};
struct Lyric {
    std::vector<LyricLine> lines;
    std::size_t syllableCount() const;
    bool anyStress() const;
};

// Errors composer.brief.lyrics: no syllable, an empty syllable ("a--b", a word ending in "-"), a stress mark alone,
// control characters other than a new line or tab, invalid UTF-8, over 4,096 bytes, over 512 syllables, or a syllable
// over 64 bytes.
Result<Lyric> parseLyric(std::string_view text);

// Whether eighth `slot` (0-based within the bar) is a strong slot of numerator/denominator.
bool lyricStrongSlot(int numerator, int denominator, int slot);

struct LyricPlacement {
    std::vector<Note> notes;   // one per placed syllable, in syllable order (ids 0)
    std::vector<std::size_t> syllable;  // index (over all lines) of the syllable of each note
    std::size_t set = 0, leftOut = 0;
    bool stressMarks = false;  // the lyric marks at least one stressed syllable
    int startBar = 0;
};

// Places `lyric` in `song` (time map, chords, key) from `startBar`; `lead` gives the pitches to keep. Syllables that do
// not fit before the end of the song (its last bar) are left out and counted.
LyricPlacement placeLyric(const Lyric& lyric, const Composition& song, int startBar, const std::vector<Note>& lead);

// Replaces the first lead-role track's notes in the placement's span by the placement (new note ids) and returns the
// report lines ("lyric: N syllables set, M left out", "lyric: no stress marks were given", or "lyric not set: no lead
// track"). The lyric starts at the first section of type verse, else bar 1. Errors: composer.brief.lyrics.
Result<std::vector<std::string>> applyLyric(Composition& song, std::string_view lyricText);

}  // namespace mg::gen
