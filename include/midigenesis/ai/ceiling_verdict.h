#pragma once
// MG-1363 (CAP-0077): the verdict on a tool loop that reached its provider-call limit. It compares the loop's own count
// of provider calls with an independent count taken at the transport, the calls the role reserved, and the final-turn
// outcome. Pure: no I/O.
#include <string>
#include <vector>
#include "midigenesis/ai/toolloop.h"

namespace mg::ai {
struct CeilingVerdict {
    int loopCalls = 0;         // ToolLoopResult::providerCalls
    int transportCalls = 0;    // counted below every provider layer
    int reservedRequests = 0;  // the role's reserved requests (MG-678 precheck)
    int expectedCalls = 0;     // maxIterations (+1 with the final turn) when the limit was reached, else loopCalls
    FinalTurn finalTurn = FinalTurn::None;
    bool stoppedByTool = false;
    bool pass = false;
    // ceiling.hidden_call (transport > loop or loop > expected), ceiling.missing_call (transport < loop: a call the loop
    // counts never arrived), ceiling.over_reservation (transport > reserved), ceiling.final_not_text (final turn Invalid),
    // ceiling.final_not_answered (an authorized final turn ended Refused or NotSent), ceiling.no_declared_stop (limit
    // reached, final turn off, not NotSent).
    std::vector<std::string> reasons;
};

CeilingVerdict verifyCeiling(const ToolLoopResult& r, const ToolLoopOptions& o, int transportCalls, int reservedRequests);
}  // namespace mg::ai
