#pragma once
// MG-1376 (CAP-0090): what one accepted song of a factory run cost, with its retries, the songs that were thrown away and the
// attempts on another route. Reads the run folder only: writes nothing, sends nothing, takes no lock. Every attempt counts as the
// runner counts it (ai/factory.h spendSoFar): its reported cost with a settled receipt, else the plan's worst case for a cell, else
// unknown, which is never 0. Contract: specs/1376-*/contracts/accepted-cost.md. Part of mg_core: no Qt, no network.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::factory {

inline constexpr const char* kAcceptedCostSchema = "mg.factory.accepted_cost/1";
inline constexpr const char* kUsdEqLabel = "USD-eq (API price estimate, not a bill)";

struct CostSum {
    double usdEq = 0;  // of the attempts whose cost is known
    int attempts = 0;
    int atWorst = 0;   // counted at the worst case: the sum is "at most"
    int unknown = 0;   // no figure at all: the sum is "at least". Never together with atWorst: a run has one worst case or none
};
struct AcceptedSong {
    int cell = 0;
    std::string title;
    CostSum song;             // all its attempts
    CostSum acceptedAttempt;  // the last one alone
    bool joinedNotAccepted = false;  // joined from several replies, and no person has accepted the join
};
struct AcceptedCostError {
    int cell = 0;
    std::string code, message;
};
struct AcceptedCostReport {
    bool mock = false;       // the program's own mock route: every cost is 0
    bool picks = false;      // accepted: the picked songs, else the delivered ones
    bool stillGoing = false;  // a live runner holds the folder: figures so far
    int cells = 0;
    std::vector<AcceptedSong> songs;
    CostSum total, discards, fallbacks;
    int discardedCells = 0;
    std::vector<AcceptedCostError> errors;  // factory.accepted_cost_pick_undelivered
};

// `now` 0: the current time. Errors: factory.run, factory.accepted_cost_mixed, factory.picks_missing, factory.picks_schema.
Result<AcceptedCostReport> acceptedCosts(const std::filesystem::path& runDir, bool usePicks, std::int64_t now = 0, const ai::factory::Liveness& live = {});
Json acceptedCostJson(const AcceptedCostReport& r, const std::string& runName);
std::string acceptedCostText(const AcceptedCostReport& r);

}  // namespace mg::factory
