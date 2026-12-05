// MG-840 (R6-264) command dispatch, see part4_cli.h.
#include "part4_cli.h"

#include "pyfmt.h"

#include <cstdio>

namespace mgledger {

bool dispatchPart4Command(const std::string& cmd, const std::vector<std::string>& args,
                          const std::optional<std::filesystem::path>& root, int& rc) {
    try {
        if (cmd == "bind") rc = runBind(args, root);
        else if (cmd == "premerge") rc = runPremerge(args, root);
        else if (cmd == "generated-files") rc = runGeneratedFiles(args, root);
        else if (cmd == "round") rc = runRound(args, root);
        else if (cmd == "amend-round6") rc = runAmendRound6(args, root);
        else return false;
    } catch (const PythonError& e) {
        // where the Python tool stops with an exception: nothing more on stdout, reason on stderr, exit 1
        std::fflush(stdout);
        std::fprintf(stderr, "mg_ledger: %s (the Python tool raises here)\n", e.what());
        rc = 1;
    }
    return true;
}

}  // namespace mgledger
