// The commands mg_evidence registers (MG-906 and later features). Each feature adds its factory here and one line in
// commands.cpp.
#pragma once

#include "cli.h"

#include <vector>

namespace mgevidence {

Command canonCommand();                // MG-906
std::vector<Command> equivCommands();  // MG-907 (equiv.h)
std::vector<Command> registryCommands();  // MG-908 (registry_commands.cpp)
std::vector<Command> freezeCommands();    // MG-914 (freeze_commands.cpp)
std::vector<Command> runnerCommands();    // MG-915 (runner_commands.cpp)
std::vector<Command> buildCommands();     // MG-916 (build_commands.cpp)

}  // namespace mgevidence
