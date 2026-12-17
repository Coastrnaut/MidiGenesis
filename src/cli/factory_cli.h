#pragma once
// MG-3656: the `factory` commands, shared by `midigenesis` (mock route) and `midigenesis_ws` (mock and Claude Code CLI
// routes). Contract: specs/3656-mg-3656-factory-batch/contracts/factory.md.
#include <ostream>
#include <string>
#include <vector>

#include "midigenesis/ai/factory.h"

namespace mg::cli {

// args: everything after `factory`. The resolver gives the routes this host offers. Returns the exit code.
int runFactoryCommand(const std::vector<std::string>& args, std::ostream& out, std::ostream& err,
                      const ai::factory::RouteResolver& resolver);

// The resolver of the Qt-free host: the mock route only; cli and api name the host that has them (exit 7).
ai::factory::RouteResolver mockOnlyResolver();

}  // namespace mg::cli
