#pragma once
// MG-3338: a passage of one album song that a later song repeats on purpose, as the person marked it. Kept with the album
// (album::Album::repriseMarks) and checked against the notes by albumDuplicates (album_duplicates.h); a mark alone never
// lifts a flag. Contract: specs/3338-mg-3338-full-review-group-draft-07b/contracts/album-reprise.md. Part of mg_core (no Qt).
#include <string>

namespace mg::analysis {

struct RepriseMark {
    std::string from;      // id of the earlier album track
    std::string fromPart;  // name of a track of that song
    int fromBar = 1, fromBarLast = 1;  // 1-based, inclusive
    std::string to;
    std::string toPart;
    int toBar = 1, toBarLast = 1;
    std::string note;  // at most 200 bytes; may be empty
    bool operator==(const RepriseMark&) const = default;
};

}  // namespace mg::analysis
