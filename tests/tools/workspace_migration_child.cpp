// MG-352: child process for the migration kill test (tests/workspace_qt/test_workspace_migration.cpp).
// Usage: workspace_migration_child <db> <statement index>
// Opens <db> writable through the SQLite adapter (which first publishes the pre-migration safety copy) with a test
// migration hook; when the migration reaches the given statement (inside the migration transaction, before that
// statement runs) it prints one line "READY migration <index>" (flushed) and blocks reading standard input. The parent
// kills it with QProcess::kill (TerminateProcess on Windows): no further code of this process runs - no rollback, no
// destructors, no close. Offline; test-time only.
#include "mg_test_main.h"
#include <QCoreApplication>

#include <cstdio>
#include <iostream>
#include <string>

#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

MG_TEST_MAIN_ARGS(workspace_migration_child, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc != 3) {
        std::fprintf(stderr, "usage: workspace_migration_child <db> <statement index>\n");
        return 2;
    }
    const std::string db = argv[1];
    const int target = std::stoi(argv[2]);
    SqliteOptions options;
    options.migrationHookForTest = [target](int version, int index) -> std::optional<mg::Error> {
        if (index == target) {
            std::printf("READY migration %d %d\n", index, version);
            std::fflush(stdout);
            std::string line;
            for (;;) std::getline(std::cin, line);  // blocks until killed (the parent never writes)
        }
        return std::nullopt;
    };
    auto store = SqliteWorkspaceStore::open(db, options);
    if (!store.ok()) {
        std::fprintf(stderr, "workspace_migration_child: %s: %s\n", store.error().code.c_str(), store.error().message.c_str());
        return 1;
    }
    std::fprintf(stderr, "workspace_migration_child: the migration finished before statement %d\n", target);
    return 3;
}
