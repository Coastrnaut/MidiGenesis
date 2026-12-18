// MG-3709: GigaMIDI selection of known released songs, de-duplicated against Lakh
// (specs/3709-mg-3709-gigamidi-selection). Pure rules over text; giga_commands.cpp does the file I/O. Nothing here
// writes a dataset file. Portable standard C++, Qt-free.
#pragma once

#include <cstddef>
#include <istream>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace mgevidence::giga {

// Pins of research's inputs (spec "Pinned rules"); the command checks them before any MIDI file is read.
extern const char* const kCsvSha256;    // Final-Metadata-Extended-GigaMIDI-Dataset-updated.csv
extern const char* const kMapSha256;    // giga-genre-map-v1.tsv
extern const char* const kRulesSha256;  // research-lakh.md with amendments 9-16 (sections 20, 22-28)
extern const char* const kAttribution;

// The drop reasons in their fixed order (FR-006): a row counts under the first that applies.
extern const std::vector<const char*> kReasons;

// FR-001: an RFC 4180 reader over a stream (quoted fields may hold commas, quotes as "" and line breaks; CRLF or LF
// ends a record). Reads through a 1 MiB buffer.
class CsvReader {
public:
    explicit CsvReader(std::istream& in);
    // The next record; false at the end of the input.
    bool next(std::vector<std::string>& fields);
    // An unterminated quoted field at the end of the input.
    bool malformed() const { return malformed_; }

private:
    bool fill();
    std::istream& in_;
    std::vector<char> buf_;
    std::size_t pos_ = 0, len_ = 0;
    bool eof_ = false, malformed_ = false;
};

// giga-genre-map-v1.tsv: header `field value genre`; values are matched case-insensitively (ASCII).
struct GenreMap {
    std::map<std::string, std::string> curated, tagtraum;  // lowercase value -> label, "(none)" or "(descriptive:...)"
};
bool parseGenreMap(std::string_view text, GenreMap& out, std::string& error);

// G1/G2 rule (amendment 4 rules 2-3): the field's values (comma-separated; brackets and quotes ignored) all map to the
// same one of the 15 labels. "" when the field is empty, a value is unmapped, "(none)" or descriptive, or two labels mix.
std::string fieldLabel(std::string_view field, const std::map<std::string, std::string>& map);

// The match score: a number, or the largest number of a list ("[0.6, 0.7]" or "0.6,0.7"). False when no number.
bool matchScore(std::string_view field, double& score);

// G3 (rule 2.4 as amendment 4 rule 4): artist group (lakh::artistGroup, amendment 12) -> label for keys with at least 3 labelled files of which one label
// holds at least 70%.
std::map<std::string, std::string> artistMajorities(const std::map<std::string, std::map<std::string, int>>& counts);

// The fields of one CSV row the rules read (GigaMIDI's Type and instrument_category columns are never read).
struct Row {
    std::string_view curated, tagtraum, artist, title, sid, score;
    std::string_view discogs, lastfm;  // amendment 16: the industrial tag only, never a genre
};

// FR-007: the one isolated eligibility decision (release evidence, identity, genre). `reason` is the first failing
// reason of no_spotify_match, match_score_below_0_5, no_artist_or_title, released_no_genre, or "" when eligible.
// `genre` and `tier` are filled whenever a genre is known, also for a dropped row (drops are counted per genre).
struct Eligibility {
    std::string reason;
    std::string genre, tier;  // tier G1, G2 or G3
    std::string artistKey;
    double score = 0.0;
};
Eligibility eligibility(const Row& row, const GenreMap& map, const std::map<std::string, std::string>& majorities);

// Amendment 16 rule 1: a GigaMIDI row is tagged industrial when its Discogs, Last.fm or tagtraum audio-text field
// contains "industrial" (ASCII case-insensitive). The tag never changes selection, genre or folds.
bool industrialTag(const Row& row);

// The artist key of a CSV artist (MG-3704's casefold key); "" for an empty or blank name.
std::string artistKeyOf(std::string_view artist);

// "./Final_GigaMIDI_V1.1_Final/<rest>" -> "<rest>"; "" for any other form.
std::string relativeMidiPath(std::string_view filePath);

}  // namespace mgevidence::giga
