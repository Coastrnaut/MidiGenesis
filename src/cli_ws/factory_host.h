#pragma once
// MG-3656: the routes `midigenesis_ws factory` offers: the scripted mock and the Claude Code CLI route (FR-013).
#include "../cli/factory_batch_cli.h"

#include <ostream>
#include <string>
#include <vector>

namespace mg::wscli {
mg::cli::HostRoutes factoryHostRoutes();
// MG-3769: `--auto-usage`: Claude Code's own usage report (MG-3662's reader, CliStudioRoute::readUsage) on the factory's
// program, with the factory route's child environment; one usage-log line per attempt in the given folder.
mg::cli::UsageReaderMaker factoryUsageReader();
// MG-4108: `factory usage --clear-suspected [--fake-claude PATH]` (args from "factory" on): removes the folder stop of the
// login's shared usage file; starts and sends nothing. 0 done (also when no stop was set), 2 refused.
int factoryClearSuspectedStop(const std::vector<std::string>& args, std::ostream& out, std::ostream& err);
}  // namespace mg::wscli
