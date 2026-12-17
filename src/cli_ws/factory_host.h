#pragma once
// MG-3656: the routes `midigenesis_ws factory` offers: the scripted mock and the Claude Code CLI route (FR-013).
#include "../cli/factory_batch_cli.h"

namespace mg::wscli {
mg::cli::HostRoutes factoryHostRoutes();
}  // namespace mg::wscli
