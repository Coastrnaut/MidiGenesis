#pragma once
// Music that was made from an older version of the song without the program knowing which (MG-4737; research report R274): an old
// score sent with the newest version token. hasNoneOfTheChanges and newerNotesGone say which newer notes would go, so that a person
// can decide. Where the program knows the version, it refuses instead (MG-4670).
// Notes are compared by what they are (part, pitch, start, length, loudness), not by number: an old score's own new note can have
// the number of a newer note. Contract: specs/4737-mg-4737-promotion-names-changed-song/contracts/promotion-report.md. Qt-free.
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::ws {


struct NotesGone {
    StableId track = 0;
    std::string trackName;
    std::vector<int> bars;  // from 1, ascending, where the notes start
    int notes = 0;
    bool operator==(const NotesGone&) const = default;
};

bool sameNotes(const Composition& a, const Composition& b);

// True when `draft` looks like it was made from `older`: the notes of `now` differ from `older`, `draft` has none of the notes that `now`
// gained, has every note back that `now` lost, and shares at least one note with `older`. The songs must number their tracks alike.
bool hasNoneOfTheChanges(const Composition& older, const Composition& now, const Composition& draft);

// The notes of `now` that `older` had not and that `after` no longer has, by track in the order of `now`.
std::vector<NotesGone> newerNotesGone(const Composition& older, const Composition& now, const Composition& after);

// "Lead, bars 3-4 (2 notes); Bass, bar 5 (1 note)"; empty for none.
std::string describeNotesGone(const std::vector<NotesGone>& parts);
Json notesGoneJson(const std::vector<NotesGone>& parts);  // [{track, track_name, bars, notes}]

}  // namespace mg::ws
