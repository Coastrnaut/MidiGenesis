#pragma once
// MG-4019 (CAP-0052): what a factory run cost per attempted song and per accepted song, how long that took, on which route, and what
// became of every planned song (the outcome tally of MG-2354). The money is the one of `factory accepted-cost` (MG-1376). Reads the run
// folder only: writes nothing, sends nothing, takes no lock. Contract: specs/4019-*/contracts/song-cost.md. Part of mg_core: no Qt, no
// network.
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "midigenesis/ai/outcome_tally.h"
#include "midigenesis/orchestration/factory_accepted_cost.h"

namespace mg::factory {

inline constexpr const char* kSongCostSchema = "mg.factory.song_cost/1";

struct TimeSummary {  // whole seconds; with count 0 the four values mean nothing
    int count = 0;
    std::int64_t min = 0, p50 = 0, p90 = 0, max = 0;  // p: the value at place ceil(p/100 * count) of the sorted times
    int missing = 0;                                  // without a time, which is never 0 seconds
};
struct SongCostLine {
    int cell = 0;
    std::string title;
    bool accepted = false;
    CostSum cost;              // all its attempts
    std::int64_t seconds = 0;  // the known times of its attempts together
    int missing = 0;           // attempts without a time
};
struct RouteLine {
    std::string route;  // cli, api, mock or unknown
    CostSum cost;
    std::int64_t seconds = 0;
    int missing = 0;
};
struct SongCostReport {
    AcceptedCostReport costs;
    int attempted = 0;                // songs with at least one attempt, whatever its result
    std::vector<SongCostLine> songs;  // the attempted ones, by number
    TimeSummary attemptTimes, songTimes;  // songTimes: the accepted songs, with their retries
    std::vector<RouteLine> routes;
    ai::OutcomeTally outcomes;  // over all planned songs; a unit's name is its number
    int toRead = 0;             // songs without usable music whose reply waits for a person
};

// `now` 0: the current time. Errors: those of acceptedCosts, and outcome.tally_invalid (a plan without songs or with a number twice).
Result<SongCostReport> songCosts(const std::filesystem::path& runDir, bool usePicks, std::int64_t now = 0, const ai::factory::Liveness& live = {});
Json songCostJson(const SongCostReport& r, const std::string& runName);
std::string songCostText(const SongCostReport& r);

}  // namespace mg::factory
