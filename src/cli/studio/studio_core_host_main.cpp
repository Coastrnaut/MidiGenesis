// midigenesis_studio_core (MG-662, R6-061): the Qt-free host of the studio command family. It runs the same command
// table as `midigenesis_ws studio` on an in-memory song loaded from --input FILE and writes outputs only to explicit
// paths; it has no persistent project store, so --project exits 7 (studio.host.no_persistent_store). Built by every
// preset including the core-only ones; links only mg_studio_cli and mg_core. No Qt, no network.
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/fs.h"
#include "studio_core.h"

namespace {

int hostMain(const std::vector<std::string>& args) {
    if (!args.empty() && args[0] == "--version") {
        if (args.size() == 1) {
            std::cout << "midigenesis_studio_core " MIDIGENESIS_VERSION "\n";
            return 0;
        }
        if (args.size() == 2 && args[1] == "--json") {
            std::cout << mg::thisBuild().versionJsonLine() << "\n";
            return 0;
        }
        std::cerr << "usage: midigenesis_studio_core --version [--json]\n";
        return mg::studio::kExitUsage;
    }
    mg::studio::Host host;
    host.program = "midigenesis_studio_core";
    return mg::studio::run(args, host, std::cout, std::cerr, std::cin);
}

}  // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    _setmode(_fileno(stdout), _O_BINARY);
    _setmode(_fileno(stdin), _O_BINARY);
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i) args.push_back(mg::pathToUtf8(std::filesystem::path(argv[i])));
    return hostMain(args);
}
#else
int main(int argc, char** argv) { return hostMain(std::vector<std::string>(argv + 1, argv + argc)); }
#endif
