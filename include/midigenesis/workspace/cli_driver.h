#pragma once
// MG-1226 (owner PG-02 "Record the real actor"): who drives a command-line caller of the workspace service. Contract:
// specs/1226-mg-1226-lock-override-records-the-real-actor/contracts/override-author.md. The classification decides only
// the author label of a version that cleared a lock with --allow-lock-override; the detection inputs (environment
// values, terminal state) are never stored. Part of mg_core: no Qt, no network, no filesystem.
#include <functional>
#include <optional>
#include <string>
#include <string_view>

#include "midigenesis/workspace/service.h"

namespace mg::ws {

// Environment markers of an agent session (an AI agent's shell): set, non-empty and not "0".
inline constexpr const char* kAgentSessionMarkers[] = {"MIDIGENESIS_AGENT_SESSION", "CLAUDECODE", "CODEX_SANDBOX"};

using EnvLookup = std::function<std::optional<std::string>(std::string_view name)>;

// AgentSession when an agent marker is present (it wins over a terminal); else Person when standard input is an
// interactive terminal; else Script. Pure.
CliDriver classifyCliDriver(bool stdinIsTerminal, const EnvLookup& env);

// The classification of this process: the real environment and standard-input terminal state, probed once.
CliDriver detectedCliDriver();

}  // namespace mg::ws
