#pragma once
// MG-3656 / MG-3665: the song factory's Claude Code CLI route, shared by `midigenesis_ws factory` and the studio's
// "ask for N" view (one route, one runner). It wraps the MG-1208 provider built through the provider factory's
// experiment_cli entry point, so every rule of that path holds: research's isolation flags, never --bare, the auth
// preflight that refuses when an API-key variable is set, one bounded child per cell, no retry and no resend, and the
// bytes about to be sent must equal the planned request. A fake program makes every response and record a mock.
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
};

std::unique_ptr<mg::ai::factory::Route> makeFactoryCliRoute(FactoryCliRouteFacts facts);

}  // namespace mg::qt
