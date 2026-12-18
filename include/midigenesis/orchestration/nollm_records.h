#pragma once
// MG-3674 amendment 002: one mg.factory.song/2 conformance record per nollm fixture (route none, no send), with the
// MG-3659 steps and the MG-3686 forward provenance record. The run's own outputs are not touched. Qt-free, offline.
// Contract: specs/3674-mg-3674-nollm-companion/amendments/002.md.
#include <map>
#include <string>
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
namespace mg::orch::nollm {
struct RecordsInput {
    std::string outDir;                         // the run folder (run.json and midi/ are already written)
    Json manifest;                              // mg.nollm.fixtures/1
    std::string manifestSha256;
    Json run;                                   // mg.nollm.run/1
    std::string runSha256;                      // sha256 of run.json's bytes
    std::map<std::string, std::string> charts;  // file name -> fixture bytes
    std::map<std::string, std::string> files;   // relative path -> bytes of the run's outputs (midi/<fixture>.mid)
    std::string binarySha256;                   // the running program
    std::string engine;                         // the tool version written on every event
};
// The header of one fixture's record (before writeHeader adds created and the seal).
Json conformanceHeader(const RecordsInput& in, const Json& chartEntry, int cell);
// Writes DIR/songs/<fixture>/ for every row. Returns the number of folders. Errors: nollm.records (with the fixture),
// and the MG-3659 writer's codes.
Result<int> writeRecords(const RecordsInput& in);
}  // namespace mg::orch::nollm
