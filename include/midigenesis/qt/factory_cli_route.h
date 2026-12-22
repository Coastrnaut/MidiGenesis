#pragma once
// MG-3656 / MG-3665: the song factory's Claude Code CLI route, shared by `midigenesis_ws factory` and the studio's
// "ask for N" view (one route, one runner). It wraps the MG-1208 provider built through the provider factory's
// experiment_cli entry point, so every rule of that path holds: research's isolation flags, never --bare, the auth
// preflight that refuses when an API-key variable is set, one bounded child per cell, no retry and no resend, and the
// bytes about to be sent must equal the planned request. A fake program makes every response and record a mock.
#include <functional>
#include <memory>
#include <optional>
#include <string>

#include "midigenesis/ai/factory.h"
#include "midigenesis/qt/cli_studio_route.h"

namespace mg::qt {

struct FactoryCliRouteFacts {
    CliProgram program;
    std::string model, effort;
    int maxTokens = 8192;
    int timeoutMs = 600000;
};

std::unique_ptr<mg::ai::factory::Route> makeFactoryCliRoute(FactoryCliRouteFacts facts);

// MG-3915 / MG-3926: the one effort check of every factory CLI route (midigenesis_ws factory and the studio's ask view and
// run page). An arm that names an effort runs only when the program's --help was read and lists --effort and that level;
// otherwise factory.cli_effort_unavailable with the reason, and nothing is sent. nullopt when the arm names no effort.
std::optional<mg::Error> factoryEffortRefusal(const CliProgram& program, const std::string& effort);

// MG-3719: the route's transmit check for one planned request. It expects exactly mg::ai::cliTransmittedText(the planned
// system text, the planned user turn), the bytes the invoker transmits; any difference refuses the send with
// factory.transmit_mismatch before the program starts. The route uses it for every send; tests call it directly.
std::function<mg::ai::ProviderFailure(const std::string&)> makeFactoryTransmitCheck(const mg::ai::StructuredRequest& planned);

}  // namespace mg::qt
