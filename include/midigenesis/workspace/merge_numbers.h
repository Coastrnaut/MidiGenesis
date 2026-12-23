#pragma once
// MG-3559: the numbers of tracks and notes in a merge. Two versions of a song both count on from where they split, so a new track here
// and a new track or note there can have the same number. Before a merge compares anything, the items of the other version get the
// numbers that they have, or will have, in the current song. Contract: specs/3559-mg-3559-merge-keeps-both-additions/contracts/.
#include <cstdint>
#include <map>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/workspace/envelope.h"

namespace mg::ws {

// Old number -> new number of tracks and notes (both count on the same numbers). An item that is not in it keeps its number.
using ItemNumbers = std::map<StableId, StableId>;
StableId numberIn(const ItemNumbers& numbers, StableId id);

// The version with the new numbers. The notes of a track, its mark "only for listening here", its engine record and the track lists of
// region locks follow.
RevisionEnvelope withNumbers(RevisionEnvelope version, const ItemNumbers& numbers);

// What the song remembers: for a version that was merged into it, the numbers of that version that are different here.
using RememberedNumbers = std::map<std::string, ItemNumbers>;  // by version id
inline constexpr const char* kMergeNumbersKey = "merge.numbers";  // key in the metadata of the song
inline constexpr std::int64_t kMaxRememberedNumbers = 1000000;    // all entries together
// MG-4263: the conflicts the person decided in a merge limited to tracks or bars: draft version id -> item key -> sha256 of
// the draft's stored form of that item. Only ids, keys and hashes, never notes or text. Left out of project files and export
// folders (core/project.h); a portable archive or a backup copies the stored versions as they are, so it is in those.
inline constexpr const char* kMergeDecidedKey = kStoredVersionsOnlyKey;
// MG-4263: the revision scope of a merge limited to tracks or bars that left part of the other version behind; the other
// version's id follows, then what was taken. The draft cleanup keeps every version named so (rest_not_merged).
inline constexpr const char* kPartialMergeScope = "partial-merge ";
// An entry that cannot be read or cannot be right is left out: a number twice, or one that the song has not given yet.
RememberedNumbers rememberedNumbers(const Composition& song);
void rememberNumbers(Composition& song, const RememberedNumbers& numbers);

// What is known from earlier merges about the numbers.
struct KnownNumbers {
    ItemNumbers inCurrent;       // number in the common version -> number in the current version
    ItemNumbers inIncoming;      // number in the common version -> number in the other version
    ItemNumbers takenBefore;     // number in the other version -> number here, for items of a version that was taken in part
    std::string incomingVersion; // the id of the other version; empty: nothing is remembered
};

// The number in the merged song for each item of `incoming` that needs a different one. An item of the common version gets the number
// that it has in the current song; a new item keeps its number if it is free or if the current song has the same item, otherwise it
// gets `next`, which counts on. A number that the song has given before is not free.
ItemNumbers numbersForMerge(const Composition& base, const Composition& current, const Composition& incoming, const KnownNumbers& known,
                            StableId& next);

// Two versions each added a track on the same channel (not the drum channel): the one in `incoming` gets the lowest free channel, so
// that each keeps its own sound. A new track that was taken before keeps the channel that it has in the song. All three songs have the numbers of the merged song. Without a free channel nothing changes.
void separateChannels(const Composition& base, const Composition& current, Composition& incoming);

// The remembered numbers of the merged song: those of the current song, those that the other version brings (with the numbers that its
// items have in the merged song), and the numbers of this merge.
RememberedNumbers numbersAfterMerge(const Composition& current, const Composition& incoming, const ItemNumbers& numbers,
                                    const std::string& incomingVersion);

}  // namespace mg::ws
