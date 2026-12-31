#pragma once
// MG-5404: which notes belong to a range of bars that is written again. A note belongs to the bars in which it starts, except an
// early first note (MG-5403, early_note.h): it belongs to the bar after the line. Everything that replaces, writes or checks the
// notes of some bars asks here. Header only, no Qt.
#include <algorithm>
#include <vector>

#include "midigenesis/core/early_note.h"
#include "midigenesis/core/score.h"

namespace mg {

struct OwnedBars {
    Tick begin = 0, end = 0;   // [begin, end)
    bool beginIsLine = false;  // early first notes of the first bar belong to the range
    bool endIsLine = false;    // a bar follows: its early first notes do not belong to the range

    bool earlyForFirst(const Note& n) const { return beginIsLine && startsEarlyFor(n.start, n.end(), begin); }
    bool earlyForNext(const Note& n) const { return endIsLine && startsEarlyFor(n.start, n.end(), end); }
    bool contains(const Note& n) const {
        if (earlyForFirst(n)) return true;
        return n.start >= begin && n.start < end && !earlyForNext(n);
    }
};

// An edge that is no bar line goes by the start tick, and so does the end of the song: no bar follows that could own the note.
inline OwnedBars ownedBars(const Composition& song, Tick begin, Tick end) {
    const auto isLine = [&](Tick t) { return t > 0 && song.timeMap.tickToBar(t).tickInBar == 0; };
    return {begin, end, isLine(begin), isLine(end) && end < song.timeMap.barToTick(song.totalBars())};
}

// The number of this rule in stored work of the evolution lab. Work stored without a number goes by the start tick alone.
inline constexpr int kEarlyNotesRule = 1;
inline OwnedBars ownedBars(const Composition& song, Tick begin, Tick end, int rule) {
    return rule >= kEarlyNotesRule ? ownedBars(song, begin, end) : OwnedBars{begin, end, false, false};
}

// Fits new notes beside the kept notes of the same pitch at the two lines of the range. A new note that would sound into the early
// first note of the next bar ends where that one starts. A new early first note starts on the line when a kept note of the bar before
// still sounds there. Kept notes are never changed; every other overlap is left to the caller.
inline void fitBesideKept(std::vector<Note>& fresh, const std::vector<Note>& kept, const OwnedBars& bars) {
    for (Note& n : fresh)
        for (const Note& k : kept) {
            if (k.pitch != n.pitch) continue;
            if (bars.earlyForNext(k) && n.start < k.start && n.end() > k.start) n.duration = k.start - n.start;
            if (bars.earlyForFirst(n) && k.start < bars.begin && k.end() > n.start && k.end() <= bars.begin) {
                n.duration = n.end() - bars.begin;
                n.start = bars.begin;
            }
        }
}

}  // namespace mg
