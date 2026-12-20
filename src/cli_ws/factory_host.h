#pragma once
// MG-3656: the routes `midigenesis_ws factory` offers: the scripted mock and the Claude Code CLI route (FR-013).
#include "../cli/factory_batch_cli.h"

namespace mg::wscli {
mg::cli::HostRoutes factoryHostRoutes();
// MG-3769: `--auto-usage`: Claude Code's own usage report (MG-3662's reader, CliStudioRoute::readUsage) on the factory's
// program, with the factory route's child environment; one usage-log line per attempt in the given folder.
mg::cli::UsageReaderMaker factoryUsageReader();
}  // namespace mg::wscli
