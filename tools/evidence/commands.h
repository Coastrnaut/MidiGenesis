// The commands mg_evidence registers (MG-906 and later features). Each feature adds its factory here and one line in
// commands.cpp.
#pragma once

#include "cli.h"

#include <vector>

namespace mgevidence {

Command canonCommand();                // MG-906
std::vector<Command> equivCommands();  // MG-907 (equiv.h)

}  // namespace mgevidence
