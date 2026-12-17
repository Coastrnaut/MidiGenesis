#pragma once
// MG-3634 (F25): the versioned map of the MG Chart and experiment commands between the `midigenesis` CLI, the studio
// CLI (`midigenesis_ws studio chart ...`) and the MCP tools (native `midigenesis_mcp` and the review stdio adapter
// scripts/morph_stdio.py). One row per pair. Each row states who owns the paths: the CLI reads and writes files the
// person names (server-owned paths); every MCP tool takes the chart, notes and reference MIDI inline and never accepts a
// client path. The parity test (mcp.chart_cli_parity) checks that every chart.* tool of the registry and every chart
// command of the CLI has a row, and compares the normalized outcomes of the native pairs.
//
// Versioning: kCliParitySchema names the map's shape. A row whose `status` changes from "parity" to anything else, a
// removed row or a changed `refusal` family is a breaking change and needs a new schema version and an MG id.
#include <string>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::mcp {

inline constexpr const char* kCliParitySchema = "mg.chart.cli_mcp_parity/1";

struct CliParityRow {
    std::string cli;           // the CLI command and form, e.g. "midigenesis chart-write"; "-" when there is none
    std::string tool;          // the MCP tool name, e.g. "chart.write"; "-" when there is none
    std::string server;        // "native" (midigenesis_mcp) or "review-stdio" (scripts/morph_stdio.py)
    std::string cliInputs;     // "files": the CLI reads the files the person names
    std::string toolInputs;    // "inline": text, notes and MIDI travel in the request; "opaque-id": a server-owned run id
    std::string refusal;       // the refusal code family both sides share, e.g. "chart.write.*"
    std::string cancellation;  // "budget": synchronous, bounded by the tool time budget; "action": status/cancel/resume
    std::string status;        // "parity", "cli-only", "mcp-only" or "pending:MG-NNNN" (built against a contract)
    std::string note;          // the documented difference, if any
};

// Every row, in a fixed order.
const std::vector<CliParityRow>& chartCliParity();
// The map as JSON: {"schema": kCliParitySchema, "rows": [...]}.
Json chartCliParityJson();

}  // namespace mg::mcp
