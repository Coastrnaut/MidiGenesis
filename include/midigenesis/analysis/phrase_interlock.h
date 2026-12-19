#pragma once
// MG-1487 interlock reading anchored to a selected phrase. The registered whole-song reading groove.complementary_coverage
// (MG-264) is unchanged; this reading applies the same sixteenth grid and part rule to the onsets inside a selected range
// of bars, names the busiest part there and reports how much the other parts fill its gaps there. Read-only,
// deterministic, Qt-free. Contract:
// specs/1487-mg-1487-evaluation-metric-catalog-and-calibration-musician-interact/contracts/phrase-interlock.md
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

struct PartFill {
    std::string part;
    int slots = 0;   // occupied sixteenth slots in the phrase
    int fills = 0;   // empty slots of the busiest part in the phrase that this part occupies
    bool operator==(const PartFill&) const = default;
};

struct PhraseInterlock {
    int firstBar = 1, lastBar = 1;  // 1-based, inclusive, after clipping to the song's last bar
    std::string busiest;            // "" when fewer than two parts sound in the phrase
    int busiestSlots = 0;
    int phraseSlots = 0;
    int unionSlots = 0;
    bool known = false;
    double share = 0.0;             // (unionSlots - busiestSlots) / (phraseSlots - busiestSlots) when known
    std::string reason;             // when unknown
    std::string songBusiest;        // the busiest part over the whole song, by the same rule
    std::vector<PartFill> others;   // other parts with an onset in the phrase, track order
    bool operator==(const PhraseInterlock&) const = default;
};

// firstBar from 1; bars >= 1. Refuses interlock.bad_phrase when firstBar < 1, bars < 1, the song has no note of positive
// length, or firstBar is after the song's last bar (the bar of the last note's last sounding tick).
Result<PhraseInterlock> phraseInterlock(const Composition& song, int firstBar, int bars);
// "bars <a>-<b>: busiest <part> (<s> of <n> slots; whole song: <part>), others fill <f> of <gaps> gaps (<share>)" or
// "bars <a>-<b>: unknown (<reason>)", then "  <part>: <slots> slots, fills <fills> gaps" per other part.
std::string phraseInterlockText(const PhraseInterlock& r);

}  // namespace mg::analysis
