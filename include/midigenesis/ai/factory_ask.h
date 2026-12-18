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

// The one planning path of "ask for N" (the studio view and `factory ask`): the MG-3653 pool of the kind (seed recorded),
// one mg.factory.cells/1 cell per brief with the note on every brief as "The person also said: ...", and MG-3656's plan
// with a pilot of min(4, N) (no pilot step when N <= 4). The folder gets run.json and the frozen requests, then ask.json,
// brief-pool.json and cells.json. Nothing is sent and no consent is written.
struct AskPlan {
    BatchRequest request;
    std::uint64_t seed = 0;
    int pilot = 0;                       // songs sent before Release (N when N <= 4)
    bool releaseStep = false;            // N > 4
    std::vector<factory::Cell> cells;
    std::string poolSha256;              // sha256 of cells.json
    std::string planSha256;              // what the one approval names (owner decision 201)
    std::filesystem::path cellsFile;
};
// Errors: factory.ask.exists (the folder is not new and empty), and the pool's and plan's own codes (factory.*, io.*).
Result<AskPlan> planAsk(const BatchRequest& request, const factory::Arm& arm, const std::filesystem::path& runDir,
                        std::uint64_t seed);

}  // namespace mg::ai
