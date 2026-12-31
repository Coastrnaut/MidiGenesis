#pragma once
// MG-3771: a factory run cell becomes a song record (mg.factory.song/2) without hand assembly. Qt-free; starts no
// program and sends nothing. Reads the run folder (run.json, run-id.json, envelope.json, cells/NNN/request.txt,
// system.txt, the latest attempt's record.json and reply.txt) and the brief pool, checks every refusal rule before any
// write, re-assembles the prompt, then writes the record through factory_record (header, send and result events with
// the attempt's original times). Fields an older run folder lacks come from documented fallbacks listed in the
// header's from_cell block. Contract: specs/3771-mg-3771-factory-record-from-cell/contracts/cli.md and data-model.md.
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/factory_record.h"

namespace mg::factory {

inline constexpr const char* kFromCellSchema = "mg.factory.from_cell/1";

struct FromCellInput {
    std::string runDir;
    int cell = 0;
    std::string songDir;
    std::string poolPath;  // "" = RUN/../pool.json
    std::string sentBriefsPath;  // MG-4228: the plan's list of stored briefs; "" = RUN/../sent-briefs.json; read only when the plan names one
    std::string gateRef;   // "" = none; used only when the attempt records no gated build
    // MG-4758, tests only: called at "folder_checked" (the song folder was found missing or empty, nothing is written yet),
    // "header_written" and "send_recorded".
    std::function<void(const std::string& step)> stepForTest;
    RecordAppendOptions appendForTest;  // MG-4758, tests only: the switches of its two entries
    std::optional<std::string> nowUtc;  // test seam for the "now" fallback, "YYYY-MM-DDTHH:MM:SSZ"
};

struct FromCellResult {
    Json header;
    std::string headerSha256;
    int attempt = 0;
    std::vector<std::pair<std::string, std::string>> fallbacks;  // {field, source}
    std::vector<std::string> warnings;  // MG-3912: seams inside a line that no person has accepted
};

// Errors: factory.from_cell_refused, factory.from_cell_route, factory.from_cell_prompt, factory.from_cell_pool,
// factory.from_cell_build, factory.from_cell_brief (MG-4228: the plan's stored brief is missing or not the plan's), factory.record_exists, factory.record_* (the record's own checks), cli.io / io.* (a read or
// write failure), cli.parse (a JSON file that is not JSON). Nothing is written on any refusal. MG-4758: after a failed
// write only the files that this call created, and that nobody changed, are removed, and the folder only when this call made
// it and it is empty; a record or file that another program put there meanwhile is refused (factory.record_exists) and kept.
Result<FromCellResult> recordFromCell(const FromCellInput& in);

}  // namespace mg::factory
