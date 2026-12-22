#pragma once
// MG-2382: two accepted changes of one session plan, made with role tools on and with tools off, compared on the music
// they change (the notes of the bars either change touches), so tool activity is never counted as an improvement when
// the accepted events are the same. Pure and read only: nothing is stored or sent.
// Contract: specs/2382-mg-2382-extends-mg-221-composer-session-ui/data-model.md.
#include <string>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::orch {

struct ToolArmComparison {
    Tick begin = 0, end = 0;  // the union of both arms' changed ranges, [begin, end); 0, 0 when neither changed a note
    std::string barText;      // "bars 1-4" (1-based)
    std::string onBarText, offBarText;  // each arm's own changed bars ("" when that arm changed no note)
    int addedOn = 0, removedOn = 0, addedOff = 0, removedOff = 0;  // notes inside the range against the base
    bool identical = false;   // both arms changed notes and their notes inside the range are equal
    std::vector<std::string> differences;  // up to 20 lines, then "and N more"
    std::string stagedNothing;             // "", "tools on", "tools off" or "both"
    std::string report;                    // the text the experiment report prints
};

inline constexpr std::size_t kToolArmDifferenceLines = 20;

// `base`: the song both arms started from; `toolsOn`/`toolsOff`: the song after the accepted change of each arm.
ToolArmComparison compareToolArms(const Composition& base, const Composition& toolsOn, const Composition& toolsOff);

}  // namespace mg::orch
