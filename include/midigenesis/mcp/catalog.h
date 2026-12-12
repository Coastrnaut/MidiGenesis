#pragma once
// MCP tool catalog and count target (MG-200). Contract: specs/200-mg-200-tool-count-target/contracts/catalog.md; generated
// document: tests/resources/generated/mcp/tool-catalog.md (midigenesis_mcp --print-catalog). Counts are reported per kind and never summed: tool
// contracts (registry size), distinct operations (contracts minus variants), and registered strategies obtained from the discovery
// tools a client uses (engines.search, evolve.operators, arrangement.templates); metrics are reported, not counted. The round-2
// target (kToolTarget) is checked on generator strategies, each discoverable (engines.search, generator.describe) and callable with
// its own parameters (generator.run). Alias: equal input schema, output schema, capabilities and class (must not exist). Variant:
// equal output schema, capabilities and class, input property names a strict subset of another tool's (role-scoped convenience).
// Toolservice layer: no Qt, no I/O.
#include <string>

#include "midigenesis/core/json.h"

namespace mg::mcp {

class ToolRegistry;

inline constexpr int kToolTarget = 100;

Json toolCatalog(const ToolRegistry& registry);
std::string toolCatalogMarkdown(const Json& catalog);  // ASCII, LF line endings

}  // namespace mg::mcp
