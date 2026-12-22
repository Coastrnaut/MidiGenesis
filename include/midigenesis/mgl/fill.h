#pragma once
// MG-3758: a fill into the next section as one transaction (specs/3758-mg-3758-transactional-fill). Part of mg_core: no Qt, no I/O,
// deterministic. The transaction sets the track's engine to the fill strategy, regenerates only the last N bars before the section and
// sets the engine back, so every other bar keeps its notes; applyTransaction keeps it all-or-nothing and undoTransaction restores the
// exact old revision.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/mgl/transaction.h"

namespace mg::mgl {

struct FillRequest {
    std::string track;
    std::string beforeSection;
    int bars = 1;                            // 1..4
    std::uint64_t seed = 1;
    std::string strategy = "tr_drum_fill";  // a registered strategy id
};

struct FillPlan {
    Transaction transaction;
    int fromBar = 0, toBar = 0;  // MGL bars of the fill
    // MG-4160: the part's PARAMs the fill engine does not take (name order); the fill bars are made without them and the
    // restore op gives the part back its whole PARAM map. Empty: the ops are exactly the ones before MG-4160.
    std::vector<std::string> paramsLeftOut;
};

// Refusals: mgl.fill.unknown_section (no such section), mgl.fill.no_bar_before (the first section), mgl.fill.bars (bars outside 1..4 or
// more bars than come before the section), mgl.fill.locked (a locked note of the track in the window, naming its bar),
// mgl.fill.section_override (a section override in the window selects another engine). A locked track or section is refused by the
// transaction itself (mgl.tx.*).
Result<FillPlan> planFill(const Project& project, const FillRequest& request);

}  // namespace mg::mgl
