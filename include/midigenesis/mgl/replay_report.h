#pragma once
// MG-3832 (extends MG-670): what a replay of a plan can say beyond "same notes". One set of settings is used for every
// compile of a report, so the numbers can be compared. Contract:
// specs/3832-mg-3832-reproduce-identities-and-trace/contracts/reproduce-report.md. Part of mg_core: no Qt, no network, no
// file I/O.
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/replay.h"

namespace mg::mgl {

struct ReplaySettings {
    std::uint64_t seed = 1;
    gen::EngineMode engineMode = gen::EngineMode::Default;
    gen::EngineFamily engineFamily = gen::EngineFamily::Declared;
    bool followChords = false;
    int drumFeelPercent = 0;
    bool songTheme = false;
    gen::PadBassGuard guard;
};
Replay replayPlan(std::string_view source, const ReplaySettings& settings);

// What a seed covers and what it does not, one sentence each. The report of `studio reproduce` and the export manifest
// use the same sentences.
const std::vector<std::string>& seedGoverns();
const std::vector<std::string>& seedDoesNotGovern();
Json textList(const std::vector<std::string>& texts);

// How far the notes of ONE stored plan vary with the seed. It says nothing about how far the answers of a model vary.
inline constexpr int kDefaultSeedCount = 8;
inline constexpr int kMaxSeedCount = 64;
inline constexpr const char* kSamplingSpreadNote =
    "This is the spread over seeds of the one stored plan. Replaying a stored plan does not estimate the sampling spread of the model that "
    "wrote it; that needs several answers to the same request.";
struct SeedDistribution {
    std::string planSha256;
    std::vector<std::uint64_t> seeds;   // 1..count
    std::vector<std::uint64_t> failed;  // seeds with which the plan does not compile; not counted as results
    std::size_t distinctResults = 0, notesMin = 0, notesMax = 0;
    std::vector<std::pair<std::string, std::size_t>> tracks;  // MTrk chunk name, number of different contents
};
SeedDistribution seedDistribution(std::string_view source, ReplaySettings settings, int count);
Json seedDistributionJson(const SeedDistribution& d);

// Other recorded plans beside the stored one, compiled with the same settings.
struct ComparedPlan {
    std::string source;  // "the stored plan" or a file name
    std::string planSha256, smfSha256;  // smfSha256 empty when the plan does not compile
    std::string reason;                 // why it cannot be compared
};
ComparedPlan comparedPlan(std::string source, const Replay& replay);
// Two entries with different labels: `recorded_plan_reproduction` (one plan, replayed) and `hosted_variability` (several
// plans, the first is the stored one).
inline constexpr const char* kReproductionLabel = "recorded plan reproduction";
inline constexpr const char* kVariabilityLabel = "hosted variability";
Json recordedPlanReproductionJson(const std::string& outputState);
Json hostedVariabilityJson(const std::vector<ComparedPlan>& plans);

}  // namespace mg::mgl
