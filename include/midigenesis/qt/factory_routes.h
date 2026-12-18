#pragma once
// MG-3661 (moved from src/cli_ws/factory_host.cpp, MG-3656 FR-013): the one route resolver of the song factory, shared by
// `midigenesis_ws factory` and the studio's Song factory panel, so both run the same routes (AC-2: no second path). The
// scripted mock route and the Claude Code CLI route over the MG-1208 provider (experiment_cli entry point: research's
// isolation flags, never --bare, the API-key preflight, one bounded child per cell, no retry, no resend, a transmit
// check that refuses bytes other than the planned request). Any other route is factory.route_unavailable; nothing is
// ever replaced by another route or by offline generation.
#include <filesystem>
#include <map>
#include <memory>
#include <string>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/result.h"

namespace mg::qt {

// options: --claude PATH (the program; default found like the studio route), and the test fake's --fake-claude PROGRAM
// and --fake-wall-limit-ms N (every response and record is then a mock).
using FactoryRouteOptions = std::map<std::string, std::string>;
Result<std::unique_ptr<ai::factory::Route>> resolveFactoryRoute(const ai::factory::Arm& arm, const FactoryRouteOptions& options = {});

}  // namespace mg::qt
