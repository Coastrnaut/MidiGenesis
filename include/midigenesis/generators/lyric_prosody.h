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
#include <optional>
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

// MG-1476: set a lyric onto an existing melody without changing it (contract:
// specs/1476-mg-1476-evaluation-melody-and-motif-musician-interact/contracts/lyric-setting.md). Each set syllable gets a
// group of one or more consecutive melody onsets (distinct note starts; zero-length notes ignored); groups are in order,
// start at the first onset and cover every onset. Among all groupings the setter takes one that puts the most stressed
// syllables on strong slots (the placeLyric rule; an onset off the eighth grid is not strong), then the most unstressed
// syllables off them, then starts each syllable as early as possible, so melismas fall toward the end. Syllables beyond
// the number of onsets are left out. Error composer.brief.lyrics when the melody has more than 4,096 onsets.
inline constexpr std::size_t kMaxLyricMelodyOnsets = 4096;
struct LyricGroup {
    std::size_t syllable = 0;  // over all lines
    std::size_t line = 0;
    std::string text;
    bool stressed = false;
    std::size_t firstOnset = 0;  // index into LyricSetting::onsets
    std::size_t noteCount = 1;   // >= 1 onsets
    Tick startTick = 0;
};
struct LyricSetting {
    std::vector<Tick> onsets;
    std::vector<LyricGroup> groups;
    std::size_t set = 0, leftOut = 0;
    std::size_t stressed = 0, stressedOnStrong = 0;  // over set syllables
    std::optional<double> share;  // stressedOnStrong / stressed; absent when no set syllable is stressed
    bool stressMarks = false;     // the lyric marks at least one stressed syllable
};
Result<LyricSetting> setLyricOnMelody(const Lyric& lyric, const TimeMap& timeMap, const std::vector<Note>& melody);

}  // namespace mg::gen
