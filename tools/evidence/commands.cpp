// The command table of mg_evidence (cli.h builtinCommands). Order here does not matter: --help sorts by name.
#include "commands.h"

namespace mgevidence {

std::vector<Command> builtinCommands() {
    return {canonCommand()};
}

}  // namespace mgevidence
