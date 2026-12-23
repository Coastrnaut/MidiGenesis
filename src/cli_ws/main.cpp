// midigenesis_ws (MG-332): workspace-enabled command line. Logic in ws_cli.cpp; this file only converts the Windows
// command line to UTF-8, creates the Qt application object the storage driver needs and binds the standard streams. No GUI.
// Network: only `studio critique run` and `studio critique s5a`, to a local model server on this computer (MG-1196,
// studio_host.cpp), and `factory`, which can start Claude Code.
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#include <QCoreApplication>

#include "midigenesis/core/fs.h"
#include "../cli/factory_batch_cli.h"
#include "studio_request_read.h"
#include "ws_cli.h"

namespace {
// MG-2215: after a request read was given up on its time limit, a reader thread may still be blocked inside the C
// runtime's standard-input read and hold the lock that a normal exit takes; flush and end the process directly.
int finish(int code) {
    if (mg::studio::requestReaderAbandoned()) {
        std::cout.flush();
        std::cerr.flush();
        std::fflush(stdout);
        std::fflush(stderr);
        std::_Exit(code);
    }
    return code;
}
}  // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    // The Qt Sql driver of the storage adapter is a plugin: plugin loading needs an application object.
    int qargc = 1;
    char qname[] = "midigenesis_ws";
    char* qargv[] = {qname, nullptr};
    QCoreApplication app(qargc, qargv);
    _setmode(_fileno(stdout), _O_BINARY);
    _setmode(_fileno(stdin), _O_BINARY);
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i) args.push_back(mg::pathToUtf8(std::filesystem::path(argv[i])));
    mg::cli::setFactoryProgram(std::filesystem::path(argv[0]));  // MG-3679: hashed into the run envelope
    return finish(mg::wscli::run(args, std::cout, std::cerr, std::cin));
}
#else
int main(int argc, char** argv) {
    // MG-4363 FR-011: a closed standard output ends with exit 3 and its sentence (the failed write), never by SIGPIPE;
    // Windows reports the closed pipe as a write error already (as the MCP server, MG-1953).
    (void)std::signal(SIGPIPE, SIG_IGN);
    QCoreApplication app(argc, argv);
    std::vector<std::string> args(argv + 1, argv + argc);
    mg::cli::setFactoryProgram(mg::pathFromUtf8(argv[0]));  // MG-3679: hashed into the run envelope
    return finish(mg::wscli::run(args, std::cout, std::cerr, std::cin));
}
#endif
