#pragma once
// MG-4967: which of some bars have another section now than in an older version of the song, because sections were swapped, moved or put
// in front. Another name alone is no move (MG-1238). Where no section stood, music that stands in other bars now counts instead.
// Contract: specs/4967-mg-4967-moved-section-is-named/contracts/moved-section.md. Qt-free.
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::ws {

struct MovedSection {
    int firstBar = 0, lastBar = 0;  // from 1
    std::string was;                // empty where no section stood
    std::string is;                 // empty when no section stands there now
    int nowFrom = 0;                // without sections: the bar (from 1) where the music of firstBar stands now
    bool operator==(const MovedSection&) const = default;
};

// `bars` count from 0. Pure; neighbouring bars with the same answer are one entry.
std::vector<MovedSection> movedSections(const Composition& older, const Composition& newer, const std::set<int>& bars);
// "sections bars 9-12: was C, is B"; "the music of bars 9-12 stands in bars 5-8 now".
std::string describeMovedSection(const MovedSection& moved);

}  // namespace mg::ws
