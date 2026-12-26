#pragma once
// MG-3665 "ask for N", its planning step, moved here from midigenesis/ai/factory_ask.h for MG-3661's integration: it
// builds the MG-3653 brief pool (orchestration), so it lives in orchestration and only the recorded orchestration -> ai
// edge is used.
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/ai/factory_ask.h"
#include "midigenesis/core/result.h"

namespace mg::factory {

// The one planning path of "ask for N" (the studio view and `factory ask`): the MG-3653 pool of the kind (seed recorded),
// one mg.factory.cells/1 cell per brief with the note on every brief as "The person also said: ...", and MG-3656's plan
// with a pilot of min(4, N) (no pilot step when N <= 4). The folder gets run.json and the frozen requests, then ask.json,
// brief-pool.json, cells.json and arm.json (MG-4850: for the Run page and `factory rerun`). Nothing is sent and no consent is written.
struct AskPlan {
    ai::BatchRequest request;
    std::uint64_t seed = 0;
    int pilot = 0;                       // songs sent before Release (N when N <= 4)
    bool releaseStep = false;            // N > 4
    std::vector<ai::factory::Cell> cells;
    std::string poolSha256;              // sha256 of cells.json
    std::string planSha256;              // what the one approval names (owner decision 201)
    std::filesystem::path cellsFile;
};
// Errors: factory.ask.exists (the folder is not new and empty), and the pool's and plan's own codes (factory.*, io.*).
Result<AskPlan> planAsk(const ai::BatchRequest& request, const ai::factory::Arm& arm, const std::filesystem::path& runDir,
                        std::uint64_t seed);

}  // namespace mg::factory
