#pragma once
// MG-3665: "ask for N songs". A Create sentence such as "make 12 funk songs with a long intro" becomes a batch request
// (count, profile, note) for the song factory; any other sentence is not a batch and stays a single Create (MG-3660).
// Qt-free and network-free; planAsk writes the plan into a new run folder and sends nothing.
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

// A song kind the factory knows: the MG-3653 profile id and the lower-case words that name it.
struct BatchKind {
    std::string profile;             // "funk", "industrial_metal"
    std::vector<std::string> words;  // "funk", "funky"
};

// The known kinds, from the genre profiles (ai/brief.h), in profile order.
std::vector<BatchKind> batchKinds();

inline constexpr int kBatchMaxCount = 1000;
inline constexpr int kBatchPilot = 4;

struct BatchRequest {
    int count = 0;
    std::string profile;
    std::string note;      // the sentence's other words, in order (may be empty); attached to every brief
    std::string sentence;  // verbatim
};

// The first count (digits, or the words one..twenty) followed by a kind word, directly or after one other word, makes a
// batch. Leading request words (make, write, create, generate, compose, give, me, please) and "song"/"songs" after the
// kind are not part of the note. No count or no kind -> nullopt (not a batch).
// Errors: factory.ask.count (the count is outside 1..1000).
Result<std::optional<BatchRequest>> parseBatchRequest(std::string_view sentence, const std::vector<BatchKind>& kinds);
Result<std::optional<BatchRequest>> parseBatchRequest(std::string_view sentence);

// The pilot: min(4, n).
int pilotSize(int n);

// A run folder name: "YYYYMMDD-HHMMSS-<profile>-<n>" in UTC.
std::string runFolderName(std::int64_t epochSeconds, std::string_view profile, int n);

// planAsk and AskPlan (the one planning path of "ask for N") are in midigenesis/orchestration/factory_ask_plan.h: they
// build the MG-3653 brief pool, which is orchestration (MG-3661 integration: no ai -> orchestration edge).

}  // namespace mg::ai
