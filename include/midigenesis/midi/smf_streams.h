#pragma once
// MG-2276 (extends MG-015): the event streams of two written SMF files (for example the files of two revisions of a
// song) compared one by one, so a check can say that an edit left every stream it did not touch unchanged. Qt-free.
#include <set>
#include <string>
#include <vector>

#include "midigenesis/midi/smf.h"

namespace mg::midi {

// One stream that differs. track: 0-based place in the file (0 = the conductor track of a type 1 file); name: the
// stream's track name event (of `after`, of `before` when removed; empty when it has none); change: "changed", "added"
// (only in `after`) or "removed" (only in `before`).
struct StreamChange {
    int track = 0;
    std::string name;
    std::string change;
};
// Streams are equal when their events are equal (absolute tick, status, meta type and data, in file order). Identical
// streams are not listed; the list is in track order.
std::vector<StreamChange> compareEventStreams(const SmfFile& before, const SmfFile& after);
// The listed streams whose track is not in `touchedTracks`; empty means every untouched stream is unchanged.
std::vector<StreamChange> untouchedStreamChanges(const std::vector<StreamChange>& changes, const std::set<int>& touchedTracks);

}  // namespace mg::midi
