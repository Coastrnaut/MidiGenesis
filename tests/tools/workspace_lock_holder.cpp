// MG-325: the "other app instance" for the two-process lock tests. Usage: workspace_lock_holder <workspace-dir>
// Opens the workspace directory as writer (creating the workspace when new), prints "holding <pid>" and waits for a
// line on stdin: "release" releases the lock cleanly, prints "released" and exits 0. The test may instead kill the
// process to simulate a crash. Exit 3 when it could not become the writer, 1 on errors, 2 on usage errors.
#include "mg_test_main.h"
#include <QCoreApplication>

#include <cstdio>
#include <iostream>
#include <string>

#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"

MG_TEST_MAIN_ARGS(workspace_lock_holder, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc != 2) {
        std::fprintf(stderr, "usage: workspace_lock_holder <workspace-dir>\n");
        return 2;
    }
    auto opened = mg::ws::openWorkspaceDirectory(argv[1], "lock-holder-1");
    if (!opened.ok()) {
        std::fprintf(stderr, "%s: %s\n", opened.error().code.c_str(), opened.error().message.c_str());
        return 1;
    }
    if (opened->readOnly) {
        std::printf("not-writer\n");
        return 3;
    }
    if (!mg::ws::WorkspaceService::open(*opened->store).ok()) {
        auto created = mg::ws::WorkspaceService::create(*opened->store, "Lock test song");
        if (!created.ok()) {
            std::fprintf(stderr, "%s: %s\n", created.error().code.c_str(), created.error().message.c_str());
            return 1;
        }
    }
    std::printf("holding %u\n", static_cast<unsigned>(opened->lock->self().pid));
    std::fflush(stdout);
    std::string line;
    while (std::getline(std::cin, line)) {
        if (line.rfind("release", 0) == 0) {
            opened->store.reset();
            auto s = opened->lock->release();
            std::printf(s.ok() ? "released\n" : "release-failed\n");
            std::fflush(stdout);
            return s.ok() ? 0 : 1;
        }
    }
    return 0;  // stdin closed: the lock is released by process exit
}
