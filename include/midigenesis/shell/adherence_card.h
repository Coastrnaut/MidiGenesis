#pragma once
// MG-3780 (MG-1696 AC-4): the adherence card of the Simple Compose page. Its items are read from the JSON that
// `midigenesis adherence <song> --prompt "<description>"` prints (analysis::briefAdherenceJson); it computes no value of
// its own. Qt-free, network-free (mg_core).
#include <string>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::shell {

struct AdherenceCardItem {
    std::string section;     // prompt | structure
    std::string constraint;  // the adherence item's constraint name
    std::string requested, actual;
    bool hard = false;
};

struct AdherenceCard {
    bool ok = false;       // the check ran
    std::string note;      // why it did not run (one sentence), when !ok
    int checked = 0;       // items checked
    std::vector<AdherenceCardItem> unmet;  // satisfied == false, in the JSON's order
    std::vector<AdherenceCardItem> notJudged;  // MG-4920: judged == false; counted neither as checked nor as unmet
};

AdherenceCard adherenceCard(const std::string& description, const Composition& song);
// Title "Not met in this song (N of M checked items)" or "Every checked item is met (M items).", then one line per
// unmet item "<constraint>: asked <requested>, got <actual>" (+ " (hard)"); the note alone when !ok. Last, one line for each
// item that isn't judged: "Not judged: <constraint>, asked <requested> (<actual>)"; the title is left out when nothing was checked.
std::vector<std::string> adherenceCardLines(const AdherenceCard& card);

}  // namespace mg::shell
