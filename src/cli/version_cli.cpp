// `midigenesis --version [--json]` (MG-645, R6-003). Legacy Qt-free CLI handler; links only mg_core.
//   midigenesis --version          the existing one-line version (unchanged)
//   midigenesis --version --json   one JSON object: compiler, fpMode, buildType, engineVersion, sourceCommit, qt
//   anything else after --version  usage error, exit 2, no JSON
// The JSON comes from the shared helper mg::thisBuild(), so midigenesis_ws and midigenesis_ws_mcp of the same tree print
// identical objects.
#include <cstdio>
#include <iostream>
#include <string>

#include "midigenesis/core/build_provenance.h"

int runVersionCommand(int argc, char** argv) {
    if (argc == 2) {
        std::cout << "midigenesis " MIDIGENESIS_VERSION "\n";
        return 0;
    }
    if (argc == 3 && std::string(argv[2]) == "--json") {
        std::cout << mg::thisBuild().versionJsonLine() << "\n";
        return 0;
    }
    std::cerr << "usage: midigenesis --version [--json]\n";
    return 2;
}
