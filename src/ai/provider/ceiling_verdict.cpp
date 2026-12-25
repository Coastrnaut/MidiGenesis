#include "midigenesis/ai/ceiling_verdict.h"
#include <algorithm>

namespace mg::ai {
CeilingVerdict verifyCeiling(const ToolLoopResult& r, const ToolLoopOptions& o, int transportCalls, int reservedRequests) {
    CeilingVerdict v;
    v.loopCalls = r.providerCalls;
    v.transportCalls = transportCalls;
    v.reservedRequests = reservedRequests;
    v.finalTurn = r.finalTurn;
    v.stoppedByTool = r.stoppedByTool;
    const int limit = std::clamp(o.maxIterations, 1, 32);
    v.expectedCalls = r.limitReached ? limit + (o.finalTurnWithoutTools ? 1 : 0) : r.providerCalls;
    if (transportCalls > r.providerCalls || r.providerCalls > v.expectedCalls) v.reasons.push_back("ceiling.hidden_call");
    if (transportCalls < r.providerCalls) v.reasons.push_back("ceiling.missing_call");
    if (transportCalls > reservedRequests) v.reasons.push_back("ceiling.over_reservation");
    if (r.finalTurn == FinalTurn::Invalid) v.reasons.push_back("ceiling.final_not_text");
    if (r.limitReached && o.finalTurnWithoutTools && !r.stoppedByTool && (r.finalTurn == FinalTurn::Refused || r.finalTurn == FinalTurn::NotSent))
        v.reasons.push_back("ceiling.final_not_answered");
    if (r.limitReached && !o.finalTurnWithoutTools && !r.stoppedByTool && r.finalTurn != FinalTurn::NotSent)
        v.reasons.push_back("ceiling.no_declared_stop");
    v.pass = v.reasons.empty();
    return v;
}
}  // namespace mg::ai
