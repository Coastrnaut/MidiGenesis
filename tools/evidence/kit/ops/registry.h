// MG-1043 (F46 KIT-02): the native kit operation registry and the transport seam. An operation is a fixed
// native function with a stable id and integer version (no script, DSL or workflow engine). Operations reach a
// provider only through Transport; this feature ships the counting spy only (no network code is linked), so the real
// send count is 0 by construction. Later features (MG-1109, MG-1061/1062) add rows; the order generator never changes.
#pragma once

#include "midigenesis/core/json.h"

#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace mgevidence::kit {

struct Transport;

// What one operation gets: the attempt, its parameters (from the plan's definition), the brief, and where to write.
struct OpContext {
    std::string attemptId;
    mg::Json params;        // the arm's params object
    mg::Json brief;         // the brief object from the plan
    std::uint64_t seed = 0; // the attempt's definition seed
    std::string briefSeed;  // decimal, from mg.kit.order/1
    std::string mode;
    std::filesystem::path workDir;  // the attempt's private output folder (cli_export children write here)
    std::filesystem::path cacheDir;  // MG-1764: the cell's own cache folder (workDir/cache), fresh for every cell
    std::string studio;             // --studio EXE (cli_export), from the command line only
    Transport* transport = nullptr;
};

// The outcome: ok with artifact bytes (written atomically by the runner), or a terminal status with code and message.
struct OpOutcome {
    std::string status = "ok";  // ok | failed | timeout | child_failed
    std::string code, message;
    std::string artifactName;   // e.g. "song.mid"
    std::string artifact;       // bytes
    std::string layer = "in_process";
    int processesStarted = 0;
    bool mock = false;          // produced from the spy's canned response
    std::optional<int> exitCode;
};

using OpFn = OpOutcome (*)(const OpContext&);

struct Operation {
    std::string id;
    std::int64_t version = 1;
    std::string mechanism;  // M1..M8 or none
    std::string route;      // none | paid | loopback
    std::string input, output;
    bool usesTransport = false;
    std::int64_t maxOutputBytes = 0;
    std::optional<std::int64_t> timeoutS;  // child operations only
    OpFn fn = nullptr;
};

// The registry rows, sorted by (id, version); (id, version) unique.
const std::vector<Operation>& operations();
const Operation* findOperation(const std::string& id, std::int64_t version);
mg::Json operationRow(const Operation& op);  // the descriptor as JSON (kit operations --describe form)
// MG-1046: adds a row for a test executable only (tests/evidence/kit/promote/planted_main.cpp registers
// planted_boundary/1 before it runs the CLI). The shipped mg_evidence never calls it, so its catalog is unchanged.
void registerTestOperation(const Operation& op);

// The transport seam. send() counts the call; the spy returns the canned mock response in mode `mock` and refuses in
// every other mode. realSends stays 0: no implementation here sends anything.
// MG-1044: when recordDir is set, every response is written as responses/<attempt id>-<seq>.json
// (mg.kit.response/1) and listed in `recorded` ({seq, file, sha256}) for the attempt's terminal line. In mode `replay`
// the spy answers from `replayResponses` (keyed "<attempt id>-<seq>", read from a recorded run), still with 0 sends.
struct Transport {
    std::string mode;
    std::int64_t mockCalls = 0;
    std::int64_t realSends = 0;
    std::filesystem::path recordDir;
    std::string attemptId;
    int seq = 0;
    mg::Json recorded = mg::Json::array();
    std::map<std::string, std::string> replayResponses;
    void beginAttempt(const std::string& id);
    std::optional<std::string> send(const std::string& request);
};

}  // namespace mgevidence::kit
