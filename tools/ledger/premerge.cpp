// MG-840 (R6-264): stub, filled by the command port.
#include "part4_cli.h"

#include <cstdio>

namespace mgledger {

int runPremerge(const std::vector<std::string>&, const std::optional<std::filesystem::path>&) {
    std::fprintf(stderr, "mg_ledger: premerge: not implemented yet\n");
    return 2;
}

}  // namespace mgledger
