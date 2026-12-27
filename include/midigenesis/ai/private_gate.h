#pragma once
// MG-4338: no AI gets a song with a private mark (Qt-free). Contract: specs/4303-mg-4303-private-marks/contracts/send-gate.md.
//
// Every request says what it holds of a song. One layer of the shared provider chain reads the marks that hold for that song now,
// directly before each attempt, and refuses a request that says nothing. Routes ask the same question a first time before
// they ask for consent, book a cost or show a preview.
#include <functional>
#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>

#include "midigenesis/core/private_marks.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

// Reads the private marks that hold for one song now, on any thread. Never fails: what can't be read is private.
using PrivateMarksSource = std::function<PrivateMarks()>;

// What a request holds of a song. A label for this computer: never sent and never part of a hash.
class SongContent {
public:
    enum class Kind { Unstated, NoSong, FullSong };
    SongContent() = default;  // nothing said: refused
    // No text, name or number that comes from a song (a brief of the person, a connection check).
    static SongContent noSong() { return SongContent(Kind::NoSong, {}, {}); }
    // Text made from `song`, whole or in part. `present` reads the marks of that song at the time of the send; without it the
    // request is refused.
    static SongContent of(const Composition& song, PrivateMarksSource present);
    // Text asked for from inside a song without its notes (its brief, its plan): the song's marks count for it.
    static SongContent askedIn(PrivateMarksSource present);
    // A plan or chart text that a person gives: private when it carries the line of a song with private parts, else no song.
    static SongContent ofText(std::string_view text);

    Kind kind() const { return kind_; }
    // The marks that hold now: those of the text's own version together with the present ones.
    PrivateMarks marksNow() const;
    // Fingerprint of the marks of the version that the text was made from.
    const std::string& madeUnder() const { return madeUnder_; }

private:
    SongContent(Kind kind, PrivateMarks own, PrivateMarksSource present)
        : kind_(kind), own_(std::move(own)), present_(std::move(present)), madeUnder_(privateMarksFingerprint(own_)) {}
    Kind kind_ = Kind::Unstated;
    PrivateMarks own_;
    PrivateMarksSource present_;
    std::string madeUnder_;
};

// The rule (stage 1): nothing said, a mark of any kind, or marks that can't be read: refused, with a sentence for the person.
// Codes: private.no_statement, private.part, private.whole_song, private.unreadable, private.unsettled.
std::optional<Error> privateRefusal(const SongContent& content);
std::optional<Error> privateRefusal(const PrivateMarks& marks);
// The words of a request, whatever it states about a song: a person can paste the text of a song with private parts into a
// sentence, a brief or a task. Such a text carries its line (core/private_marks.h) and is refused: private.text.
std::optional<Error> privateTextRefusal(std::initializer_list<std::string_view> words);
// MG-4341: the line that stands beside every AI feature before the send: the refusal, or that nothing is marked.
std::string privateSendLine(const PrivateMarks& marks);
// MG-4339: what an AI or a connected assistant reads instead of any of these codes. The person and the local record see the real one.
inline constexpr const char* kPrivateRefusedCode = "private.refused";
inline constexpr const char* kPrivateRefusedText = "This isn't available for this song.";
inline bool isPrivateRefusal(const std::string& code) { return code.rfind("private.", 0) == 0; }

}  // namespace mg::ai
