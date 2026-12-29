// MG-567 test helper: the "other machine". Usage: fault_portable_import <archive> <target folder>. Imports the portable
// archive into a NEW song folder through the hostile-archive gates (MG-354), opens it like the studio does and prints
//   profile <USERPROFILE as seen by this process>
//   transcripts <count>
//   canonical <portable canonical state>
// This source calls the workspace adapter only - no transcript cipher, no credential store, no provider code - so a song
// that opens here needs no DPAPI key and no secret. It is started as a part of the shared mg_qt_tests program, which
// contains those parts for other tests. Exit 0 on success, 2 on any failure (the error code is printed).
#include "mg_test_main.h"
#include <QCoreApplication>

#include <cstdio>
#include <cstdlib>
#include <string>

#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "portable_canonical.h"

MG_TEST_MAIN_ARGS(fault_portable_import, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc != 3) return 2;
    const QStringList args = QCoreApplication::arguments();
    const std::string archive = args.at(1).toUtf8().toStdString();
    const std::string target = args.at(2).toUtf8().toStdString();
    auto imported = mg::ws::importArchiveAsNewWorkspace(archive, target, "workspace.sqlite", mg::ws::sqliteStoreOpener());
    if (!imported.ok()) {
        std::printf("error import %s\n", imported.error().code.c_str());
        return 2;
    }
    auto store = mg::ws::SqliteWorkspaceStore::open(target + "/workspace.sqlite");
    if (!store.ok()) {
        std::printf("error open %s\n", store.error().code.c_str());
        return 2;
    }
    auto problems = store.value()->integrityProblems();
    if (!problems.ok() || !problems.value().empty()) {
        std::printf("error integrity\n");
        return 2;
    }
    std::size_t transcripts = 0;
    {
        auto rd = store.value()->read();
        if (!rd.ok()) return 2;
        auto list = rd.value()->transcriptList();
        if (list.ok()) transcripts = list.value().size();
    }
    auto canonical = mg::test::portableCanonical(*store.value());
    if (!canonical.ok()) {
        std::printf("error canonical %s\n", canonical.error().code.c_str());
        return 2;
    }
    const char* profile = std::getenv("USERPROFILE");
    std::printf("profile %s\n", profile ? profile : "");
    std::printf("transcripts %zu\n", transcripts);
    std::printf("canonical %s\n", canonical.value().c_str());
    std::fflush(stdout);
    return 0;
}
