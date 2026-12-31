#pragma once
// MG-4303 private marks (Qt-free core). Contract: specs/4303-mg-4303-private-marks/contracts/private-marks.md.
//
// A person marks a track, bars, a section or the whole song private; such a song is not given to any AI. The marks are
// stored in the song: Composition::metadata["privacy.marks"] holds a compact JSON array sorted by number, and a song with
// this key is written as document version 2, so an older program refuses it instead of ignoring the marks. Without marks
// the key is absent and every byte stays as before. Marks that can't be read count as "the whole song is private".
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg {

inline constexpr const char* kPrivateMarksKey = "privacy.marks";
inline constexpr std::size_t kMaxPrivateMarks = 256;

enum class PrivateMarkKind { Song, Track, Section, Bars };
std::string privateMarkKindName(PrivateMarkKind k);  // song, track, section, bars

struct PrivateMark {
    std::string id;  // "pm<n>", n = 1..999999
    PrivateMarkKind kind = PrivateMarkKind::Song;
    std::vector<StableId> tracks;   // ascending, unique; Track: one or more; Bars: empty = all tracks; Song, Section: empty
    Tick start = 0, end = 0;        // [start, end); Section and Bars only
    std::string by = "person";      // person | program (set by the program to protect more, never less)
    std::string at;                 // UTC time, 0..32 printable characters
    std::vector<std::string> lost;  // Song mark of the program: the marks that lost their place
    bool operator==(const PrivateMark&) const = default;
};

enum class PrivateState { None, Some, Whole, Unreadable, Unsettled };

struct PrivateMarks {
    PrivateState state = PrivateState::None;
    std::vector<PrivateMark> marks;  // empty when unreadable; of a copy that nobody compared yet, its own marks
    bool uncheckedCopy = false;      // only with Unreadable: a restored copy that nobody compared with its original yet
    bool damagedHistory = false;     // only with Unreadable: a history record of the song can't be read, and the person didn't open the song yet
    bool personOpens() const { return uncheckedCopy || damagedHistory; }  // "Open to AI" ends it
    bool any() const { return state != PrivateState::None; }
};

// The marks of a song. Never fails: a value that can't be read gives Unreadable.
PrivateMarks privateMarksOf(const Composition& c);
// Quick question without reading the list.
inline bool hasPrivateMarks(const Composition& c) { return c.metadata.count(kPrivateMarksKey) != 0; }
// Checks, sorts and writes the marks; an empty list removes the key. More than 256 marks become one mark on the whole song.
// Errors: private.bad_mark. On error `c` is unchanged.
Status setPrivateMarks(Composition& c, std::vector<PrivateMark> marks);
// Takes the marks as they are stored, readable or not, away (for comparing content).
Composition withoutPrivateMarks(Composition c);
// The next free number, over all given lists: "pm<n>".
std::string nextPrivateMarkId(const std::vector<PrivateMark>& a, const std::vector<PrivateMark>& b = {}, int usedNumbers = 0);
int highestPrivateMarkNumber(const std::vector<PrivateMark>& marks);
// "none", "unreadable", or the SHA-256 of the canonical list.
std::string privateMarksFingerprint(const PrivateMarks& m);
std::string privateMarksJson(const std::vector<PrivateMark>& marks);
// The marks of two lists together; a number in both is taken from `a`. Unreadable wins.
PrivateMarks joinPrivateMarks(const PrivateMarks& a, const PrivateMarks& b);
// Whether the whole track, or this place on it, is covered.
bool privateMarkCovers(const PrivateMark& m, StableId track);
bool trackHasPrivatePart(const PrivateMarks& m, StableId track);
// Whether some of this music is private. Marks that can't be read cover everything.
bool isPrivatePlace(const PrivateMarks& m, StableId track, Tick start, Tick end);
// Marks this range on the track for the program, unless it is covered already. Used where private music comes in from another song.
void markPrivatePlace(Composition& c, StableId track, Tick start, Tick end);
// "track 'Lead'", "bars 9-12 on all tracks", "the whole song": for the person only, never for an AI.
std::string describePrivateMark(const PrivateMark& m, const Composition& c);

// ---- setting a mark (the window and the command line build the same one) ----
struct PrivateMarkPlace {
    PrivateMarkKind kind = PrivateMarkKind::Song;
    std::vector<StableId> tracks;  // Track: one or more; Bars: none = all tracks
    std::size_t section = 0;       // Section: index in Composition::sections
    int startBar = 0, endBar = 0;  // Bars: from 0, end not included
};
// The mark of this place, without a number. Errors: private.bad_mark (no such track, section or bars), with a sentence for the person.
Result<PrivateMark> privateMarkFor(const Composition& c, const PrivateMarkPlace& place);
// The word for a track or a place in a list: "", "partly private" or "private". Marks that can't be read make everything private.
std::string privateTrackWord(const PrivateMarks& m, StableId track);
std::string privatePlaceWord(const PrivateMarks& m, const Composition& c, Tick start, Tick end);
// What AI features could get again when this mark goes, for the question at removal.
std::string privateRemovalText(const PrivateMark& m, const Composition& c);

// ---- keeping marks when a song changes (private_marks_follow.cpp) ----
struct KeepPrivateMarks {
    std::vector<std::string> removed;  // marks the person has removed: neither kept nor brought back
    bool rebuilt = false;              // the song was made anew (compile, import): a marked track that isn't found is lost
    bool otherSong = false;            // `after` is another song: only copies of marked music count
    bool missingIsGone = false;        // `after` is another branch: a track it doesn't have isn't lost there, and its mark isn't put there
    bool otherVersion = false;         // `after` is a version from elsewhere in the song's history: a track it doesn't have isn't lost, and the mark goes along
    int usedNumbers = 0;               // numbers up to this one are taken, also where neither song shows it
    std::string at;                    // time for marks the program adds
};
// Gives `after` every mark of `before`: ranges follow their music, copies of marked music get a mark, and a mark whose place is
// lost makes the whole song private (Unsettled). A mark of a track or of bars that were deleted stays too: earlier versions still
// have that music, and only the person ends a mark. It names the track by its number; deleted bars leave a range of one tick, which
// takes the bars in again when they come back. Marks that `after` has of its own stay. Unreadable marks of either song make `after` unreadable. Does nothing when `before` has no marks.
void keepPrivateMarks(const Composition& before, Composition& after, const KeepPrivateMarks& options = {});
// Marks of `before` that `after` lacks or holds with a smaller place, by number ("unreadable" for an unreadable list that
// is gone).
std::vector<std::string> missingPrivateMarks(const Composition& before, const Composition& after);
// Marks of `marks` whose music, or whose track settings, differ between the two songs.
std::vector<std::string> changedPrivateParts(const PrivateMarks& marks, const Composition& before, const Composition& after);

// ---- plan and chart text ----
// A plan or chart text from a song with marks carries this comment line; MidiGenesis treats such a text as private.
inline constexpr std::string_view kPrivateTextLine = "// midigenesis-private: this text comes from a song with private parts";
bool isPrivateText(std::string_view text);
std::string withPrivateLine(std::string text);  // adds the line at the top unless it is there
// The text as a song keeps it: the lines that say "private" are left out, because the song's own marks say it there.
std::string withoutPrivateLine(std::string_view text);
// The song becomes private as a whole unless it has marks: a song written from such a text, or made from a song with private parts.
void markWholeSongPrivate(Composition& c);

// What the person reads when a file is written from the song: "" when nothing in it is marked.
std::string privateFileNote(const PrivateMarks& marks);

}  // namespace mg
