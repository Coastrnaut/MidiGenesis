#pragma once
// MG-3666 (owner decision 200, factory parity checklist G-6): the parity proof of the in-app song factory against the
// harness that made the 400. (1) Re-judge: every song of a delivered catalogue is re-read from its chart text and
// re-judged by the MG-3657 post-step (a scratch song folder under the report's folder, rule set judge-400 by default, no
// model call), then compared with the harness status table (number, state, reasons, folder). (2) Run: the record of an
// MG-3656 batch run over planted cells (scripted mock route, no real call) is counted and compared with an expected
// record. Report mg.factory.parity/1. Reads the catalogues only; writes only under the report's folder, never inside a
// catalogue or MidiGenesis-out. Qt-free, offline. Spec: specs/3666-mg-3666-factory-parity-proof/.
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::orch::factory {

inline constexpr const char* kParitySchema = "mg.factory.parity/1";

struct ParityCatalogue {
    std::string profile;    // funk | industrial
    std::string catalogue;  // the album folder (song folders below it)
    std::string status;     // the harness status table (tab separated, header row)
    std::string overrides;  // optional: number, rule, author, reason (tab separated, header row); rule `import` = import
    std::string reasonMap;  // optional: JSON {"harness reason prefix": "rule code"}
    std::string prints;     // optional: a likeness print store passed to the post-step as its catalogue
};
struct ParityOptions {
    std::vector<ParityCatalogue> catalogues;
    std::string rules = "judge-400";
    std::string fakeRun;    // optional: an MG-3656 run folder
    std::string expected;   // with fakeRun: the expected run record (mg.factory.parity.expected/1)
    std::string out;        // the report file; its folder holds the scratch song folders
    std::string binarySha256;  // sha256 of the running program, recorded in the report's `build` ("" = unknown)
};
struct ParityResult {
    Json report;            // mg.factory.parity/1
    bool clean = false;     // every row agree, override or import, and no run difference
};
// Header-named columns of a harness status table: [{number, state, reasons, folder}]. Errors: factory.io,
// factory.parity_status_column (names the missing column).
Result<std::vector<std::map<std::string, std::string>>> statusRows(const std::string& path);
// Counts of a batch run folder: cells, states (replied, held, refused, failed, uncertain, pending), joins, seams by kind,
// attempts, mock and non-mock attempt records. Errors: factory.io, factory.parity_run.
Result<Json> runCounts(const std::string& runDir);
// Errors: factory.usage, factory.io, factory.holdout_path, factory.parity_out_path, factory.parity_status_column,
// factory.parity_key_variable (an API-key variable is set), factory.parity_run.
Result<ParityResult> parity(const ParityOptions& options);

}  // namespace mg::orch::factory
