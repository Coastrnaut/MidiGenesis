// MG-840 (R6-264): stub, filled by the command port.
#include "part4_cli.h"

#include <cstdio>

namespace mgledger {

int runRound(const std::vector<std::string>&, const std::optional<std::filesystem::path>&) {
    std::fprintf(stderr, "mg_ledger: round: not implemented yet\n");
    return 2;
}

int runAmendRound6(const std::vector<std::string>&, const std::optional<std::filesystem::path>&) {
    std::fprintf(stderr, "mg_ledger: amend-round6: not implemented yet\n");
    return 2;
}

}  // namespace mgledger
