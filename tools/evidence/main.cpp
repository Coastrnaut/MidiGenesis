// mg_evidence: the Round 7 evidence tool (MG-906 skeleton; owner Q2: a separate tool beside mg_ledger). Qt-free and
// network-free repository tooling that ports the evidence governance of scripts/experiments/evidence.py, freeze.py and
// studio.py into C++; it links mg_core (JSON, sha256, statistics) and mg_ledger_lib (process helper) only.
//
//   mg_evidence --help [--json] | --version --json | <command> [options] [--json]
//
// Exit codes (R6-061): 0 done, 1 internal, 2 usage, 3 io, 5 validation, 7 refused. stdout is binary, LF only.
#include "cli.h"
#include "proc.h"

#include <cstdio>
#include <string>
#include <vector>

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#endif

int main(int argc, char** argv) {
#if defined(_WIN32)
    _setmode(_fileno(stdout), _O_BINARY);  // LF only, the same bytes on every platform
    _setmode(_fileno(stderr), _O_BINARY);
#endif
    if (argc > 0) mgevidence::setProgramPath(argv[0]);
    std::string out, err;
    const int rc = mgevidence::runCli(std::vector<std::string>(argv + 1, argv + argc), out, err);
    std::fwrite(out.data(), 1, out.size(), stdout);
    std::fwrite(err.data(), 1, err.size(), stderr);
    std::fflush(stdout);
    std::fflush(stderr);
    return rc;
}
