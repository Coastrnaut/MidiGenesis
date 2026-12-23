#pragma once
// MG-3656 / MG-3665: the song factory's Claude Code CLI route, shared by `midigenesis_ws factory` and the studio's
// "ask for N" view (one route, one runner). It wraps the MG-1208 provider built through the provider factory's
// experiment_cli entry point, so every rule of that path holds: research's isolation flags, never --bare, the auth
// preflight that refuses when an API-key variable is set, one bounded child per cell, no retry and no resend, and the
// bytes about to be sent must equal the planned request. A fake program makes every response and record a mock.
#include <functional>
#include <memory>
#include <string>

#include "midigenesis/ai/factory.h"
#include "midigenesis/qt/cli_studio_route.h"

namespace mg::qt {

struct FactoryCliRouteFacts {
    CliProgram program;
    std::string model, effort;
    int maxTokens = 8192;
    int timeoutMs = 600000;
    bool allowContinuation = false;  // MG-3912: the arm's setting; false ends the call when Claude Code continues by itself
    // MG-4227, MG-4279: set by the studio (its stored network mode is Offline or "Local only"); each send is then refused
    // (net.offline, net.local_only) before any program starts. Unset (the command line): no check.
    NetworkCheck offline;
};

std::unique_ptr<mg::ai::factory::Route> makeFactoryCliRoute(FactoryCliRouteFacts facts);

// MG-3719: the route's transmit check for one planned request. It expects exactly mg::ai::cliTransmittedText(the planned
// system text, the planned user turn), the bytes the invoker transmits; any difference refuses the send with
// factory.transmit_mismatch before the program starts. The route uses it for every send; tests call it directly.
std::function<mg::ai::ProviderFailure(const std::string&)> makeFactoryTransmitCheck(const mg::ai::StructuredRequest& planned);

}  // namespace mg::qt
