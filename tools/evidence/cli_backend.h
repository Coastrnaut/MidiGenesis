// MG-1221: the cell record contract mg.evidence.cell_backend/1 (specs/1221-mg-1221-evidence-backend-field/contracts/
// cell-backend.md). Every experiment cell record names its backend (api or cli); a CLI cell also carries its CLI version,
// binary hash, host, auth mode, the research v2 isolation flags, the cannot-match list, the cost basis and the transcript
// hash (owner rulings Q2, Q5, Q7, Q8 of 2026-12-11; research C1 for loop_turn_budget). MG-1222's pooling check reuses the
// validator. Read-only: no environment, no credential file, no program start, no network (Q6).
#pragma once

#include "cli.h"

#include <cstdint>
#include <string>
#include <vector>

namespace mgevidence::clibackend {

inline constexpr const char* kCellSchema = "mg.evidence.cell_backend/1";
inline constexpr const char* kFieldsReportSchema = "mg.evidence.backend_fields_report/1";

// Research v2 §3 isolation items, one key each (owner Q8).
inline const std::vector<std::string> kIsolationItems = {
    "tools_off",          "strict_mcp_config",   "permission_mode",   "no_session_persistence",
    "disable_claude_mds", "disable_auto_memory", "setting_sources",   "disable_all_hooks",
    "disable_slash_commands", "disallowed_tools"};
// Research v2 §4: the known differences stated for every CLI cell (minimum of `cannot_match`).
inline const std::vector<std::string> kCannotMatchMinimum = {"sampling_not_controlled", "cli_system_prompt_wraps",
                                                             "tools_over_mcp", "rerun_not_reproducible"};
// Fields only a CLI cell may carry.
inline const std::vector<std::string> kCliOnlyFields = {"cli_version",  "cli_binary_sha256", "host",
                                                        "auth_mode",    "isolation_flags",   "cannot_match",
                                                        "cost_basis",   "transcript_sha256", "transcript_path"};

struct CellRecord {
    int line = 0;  // 1-based line in the input
    std::string cellId;
    std::int64_t attempt = 1;
    std::string backend;  // "api" or "cli"
    bool mock = false;
    std::int64_t loopTurnBudget = 0;
    std::string cliVersion;  // CLI cells only
    std::string safetyStopGroup;  // MG-4164: "", answered_after_safety_stop or safety_stop_unknown (optional field safety_stop_group)
};

struct CellSet {
    std::vector<CellRecord> cells;  // input order
    std::int64_t api = 0, cli = 0;
};

// Validates every line of `text` (one JSON object per line; blank lines skipped). Throws EvidenceError(kExitRefused,
// "<prefix>.<detail>", "line L cell <id>: <field>: <reason>") at the first defect; prefix is backend_fields.
CellSet validateCellRecords(const std::string& text);

}  // namespace mgevidence::clibackend

namespace mgevidence {
Command backendCheckCommand();  // MG-1222 (cli_backend_check.cpp)
Command laneSwitchAnnounceCommand();  // MG-1220 (lane_switch.cpp)
Command laneSwitchGuardCommand();     // MG-1220 (lane_switch.cpp)
}  // namespace mgevidence
