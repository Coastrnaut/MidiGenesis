#pragma once
// Shared helpers for the MG-762 decision log tests: run a scripted loop with a decision log and read the run's records.
#include "../loop/auto_loop_common.h"
#include "midigenesis/orchestration/autonomy_log.h"

namespace autolog {
using namespace autoloop;

inline std::vector<MockScript> mockScripts(const fs::path& root) {
    std::vector<fs::path> paths;
    for (const auto& e : fs::directory_iterator(root / "tests/r6/autonomy/scripts"))
        if (e.path().extension() == ".json") paths.push_back(e.path());
    std::sort(paths.begin(), paths.end());
    std::vector<MockScript> out;
    for (const auto& p : paths) out.push_back(mockScriptFromJson(Json::parse(readFile(p)).take()).take());
    return out;
}

inline std::vector<DecisionRecord> runRecords(const std::vector<DecisionRecord>& all, int run) {
    std::vector<DecisionRecord> out;
    for (const auto& r : all)
        if (r.run == run) out.push_back(r);
    return out;
}

}  // namespace autolog
