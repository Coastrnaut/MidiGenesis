// MG-676 (R6-023) full-build program of core.r6_archive_data_only and core.r6_archive_cross_version: the Qt-free checks
// of r6_archive_checks.h plus those that need the SQLite project store (workspace_qt):
//   data_only:     real exports of a SQLite workspace with renders on (default) and off; inspect, database-free read
//                  and import of the archive with renders.
//   cross_version: the committed fixture is fully inspected and imported, and every head of its archived snapshot,
//                  re-rendered by the current build, gives the archived render bytes (scenario 2.3).
#include <QCoreApplication>

#include "mg_test_main.h"
#include "r6_archive_checks.h"

#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

namespace {
using namespace mg::ws;
namespace fs = std::filesystem;

std::vector<std::pair<std::string, std::string>> sorted(std::vector<std::pair<std::string, std::string>> v) {
    std::sort(v.begin(), v.end());
    return v;
}

int dataOnlySqlite(const fs::path& work) {
    std::error_code ec;
    fs::remove_all(work / "sqlite", ec);
    fs::create_directories(work / "sqlite" / "song", ec);
    fs::create_directories(work / "sqlite" / "out", ec);
    auto opened = SqliteWorkspaceStore::open(mg::pathToUtf8(work / "sqlite" / "song" / "song.db"));
    R6A_CHECK(opened.ok());
    auto store = std::move(opened).take();
    if (r6a::buildWorkspace(*store) != 0) return 1;
    // Renders on (default).
    ArchiveRequest on;
    on.target = mg::pathToUtf8(work / "sqlite" / "out" / "with.mgarchive");
    R6A_CHECK(on.renders);
    auto with = exportArchive(*store, on, sqliteStoreOpener());
    R6A_CHECK(with.ok());
    R6A_CHECK(with->renderedHeads == 2 && with->renderBytes > 0);
    std::uint64_t listedRenderBytes = 0;
    for (const auto& e : with->manifest.entries)
        if (e.name.rfind(kArchiveRendersPrefix, 0) == 0) listedRenderBytes += e.bytes;
    R6A_CHECK(listedRenderBytes == with->renderBytes);
    std::printf("r6_archive_sqlite_check: size cost %llu render bytes in an archive of %llu bytes\n",
                static_cast<unsigned long long>(with->renderBytes), static_cast<unsigned long long>(with->bytes));
    auto read = readArchiveRenders(on.target);
    R6A_CHECK(read.ok() && read->files.size() == 5);
    {
        auto reader = store->read();
        R6A_CHECK(reader.ok());
        if (r6a::checkRenderSet(read->files, *reader.value(), false, 2) != 0) return 1;
    }
    auto inspected = inspectArchive(on.target, mg::pathToUtf8(work / "sqlite" / "inspect"), sqliteStoreOpener());
    R6A_CHECK(inspected.ok() && !inspected->renderDirectory.empty());
    for (const auto& [name, bytes] : read->files)
        R6A_CHECK(r6a::readAll(mg::pathFromUtf8(inspected->renderDirectory) / name.substr(8)) == bytes);
    auto imported = importArchiveAsNewWorkspace(on.target, mg::pathToUtf8(work / "sqlite" / "imported"), "song.db", sqliteStoreOpener());
    R6A_CHECK(imported.ok());
    R6A_CHECK(!fs::exists(work / "sqlite" / "imported" / "renders"));  // import ignores the renders
    // Renders off: the MG-353 layout exactly.
    ArchiveRequest off;
    off.target = mg::pathToUtf8(work / "sqlite" / "out" / "without.mgarchive");
    off.renders = false;
    auto without = exportArchive(*store, off, sqliteStoreOpener());
    R6A_CHECK(without.ok() && without->renderBytes == 0 && without->renderedHeads == 0);
    for (const auto& e : without->manifest.entries) R6A_CHECK(e.name.rfind(kArchiveRendersPrefix, 0) != 0);
    auto none = readArchiveRenders(off.target);
    R6A_CHECK(none.ok() && none->empty());
    auto inspected2 = inspectArchive(off.target, mg::pathToUtf8(work / "sqlite" / "inspect2"), sqliteStoreOpener());
    R6A_CHECK(inspected2.ok() && inspected2->renderDirectory.empty());
    return 0;
}

int crossVersionSqlite(const fs::path& fixtureDir, const fs::path& work) {
    auto ej = mg::Json::parse(r6a::readAll(fixtureDir / "expected.json"));
    R6A_CHECK(ej.ok());
    const std::string archive = mg::pathToUtf8(fixtureDir / ej.value()["archive"].asString());
    std::error_code ec;
    fs::remove_all(work / "sqlite", ec);
    fs::create_directories(work / "sqlite", ec);
    auto inspected = inspectArchive(archive, mg::pathToUtf8(work / "sqlite" / "inspect"), sqliteStoreOpener());
    R6A_CHECK(inspected.ok());
    auto renders = readArchiveRenders(archive);
    R6A_CHECK(renders.ok());
    // Re-render every head of the archived snapshot with the current build.
    // MG-1718: the archived copy is at an older schema, so it is read through a private upgraded copy (a read-only open
    // cannot upgrade it); the archived file itself is not written.
    auto snap = openBackupCopy(mg::pathToUtf8(mg::pathFromUtf8(inspected->backupDirectory) / kBackupDatabaseFile), sqliteStoreOpener());
    R6A_CHECK(snap.ok());
    auto reader = snap.value().store->read();
    R6A_CHECK(reader.ok());
    auto set = renderHeads(*reader.value());
    R6A_CHECK(set.ok());
    R6A_CHECK(sorted(r6a::asPairs(set.value())) == sorted(renders->files));
    if (r6a::checkRenderSet(renders->files, *reader.value(), false, set->renderedHeads) != 0) return 1;
    auto imported = importArchiveAsNewWorkspace(archive, mg::pathToUtf8(work / "sqlite" / "imported"), "song.db", sqliteStoreOpener());
    R6A_CHECK(imported.ok());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_archive_sqlite_check, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const std::string mode = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (mode == "data_only" && argc == 3) {
        const fs::path work = mg::pathFromUtf8(argv[2]);
        rc = r6a::dataOnlyCore(work);
        if (rc == 0) rc = dataOnlySqlite(work);
    } else if (mode == "cross_version" && argc == 4) {
        const fs::path fixture = mg::pathFromUtf8(argv[2]), work = mg::pathFromUtf8(argv[3]);
        rc = r6a::crossVersionCore(fixture, work);
        if (rc == 0) rc = crossVersionSqlite(fixture, work);
    } else {
        std::fprintf(stderr, "usage: r6_archive_sqlite_check data_only <work> | cross_version <fixture dir> <work>\n");
    }
    if (rc == 0) std::printf("r6_archive_check: OK (%s, with project store)\n", mode.c_str());
    return rc;
}
