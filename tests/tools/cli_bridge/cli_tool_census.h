#pragma once
// MG-1213: the no-send census of a CLI cell's tools. It proves the CLI was offered the same tools as the API request
// (name, description and input schema, by per-tool digest), that the CLI offered nothing else at session start, and which
// tools were used; it records the backend divergences (no strict schemas in the CLI, whole-loop call cap). Pure C++, no
// network, no process. Contract: specs/1213-mg-1213-cli-tool-census/contracts/census.md.
#include <optional>
#include <string>
#include <vector>

#include "bridge_protocol.h"

namespace mg::clibridge {

struct CensusInput {
    std::vector<ai::ToolDefinition> apiTools;          // what the API request carries
    std::vector<Json> bridgeTools;                     // the bridge's tools/list entries
    std::optional<std::vector<std::string>> cliOffered;  // the CLI's session-start tool names (system/init), if reported
    std::vector<std::string> used;                     // tools called, in order (BridgeHost::toolsCalled)
    bool mock = true;
};

// SHA-256 (lowercase hex) of the canonical JSON dump of {"description","inputSchema","name"}.
std::string toolDigest(const Json& projected);
Json cliToolCensus(const CensusInput& in);

}  // namespace mg::clibridge
