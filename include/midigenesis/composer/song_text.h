#pragma once
// MG-3545: opens a song text (the plain text format of the 26-track industrial songs, see
// specs/3545-mg-3545-open-song-texts/) as a song. The notes equal those that `build_song.py` writes from the same text.
// The file is only read: its text is data, never run and never followed. No Qt, no network.
#include <cstddef>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::songtext {

struct Limits {
    std::size_t maxBytes = 4u * 1024u * 1024u;
    std::size_t maxLines = 100'000;
    std::size_t maxLineBytes = 64u * 1024u;  // after the repetitions of the line are written out
    int maxBars = 4'000;                     // of the song, and of one pattern
    std::size_t maxEvents = 1'000'000;       // notes and controllers together
};

// Something worth saying about one line.
struct LineNote {
    int line = 0;          // from 1; 0: about the whole text
    bool leftOut = false;  // true: the line, or a part of it, is not in the song
    std::string what;
    std::string text;      // the line itself, shortened
};
// "line 12: unknown drum 'gong'   [gong X...]"
std::string describe(const LineNote& n);

struct SongText {
    Composition song;
    std::vector<LineNote> notes;
};

// Errors: songtext.too_large, songtext.too_many_lines, songtext.too_long (bars, notes or work), songtext.not_a_song
// (no statement of the format was read), songtext.no_notes.
Result<SongText> read(std::string_view text, const Limits& limits = {});
Result<SongText> readFile(const std::string& path, const Limits& limits = {});
// Only the song, for the commands that take any song file. Every line that was not read, and every remark, is written to `report`,
// one line each.
Result<Composition> loadScore(const std::string& path, std::ostream& report);

// True for a file name that ends in .txt (any letter case).
bool isSongTextPath(std::string_view path);

}  // namespace mg::songtext
