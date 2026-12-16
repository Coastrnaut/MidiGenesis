// MG-1282 full-build checks of replacing an existing portable archive, on a real SQLite workspace:
//   archive_replace_check replace  <work>   core.archive_replace_existing: exportArchive with `replace`; a failed replace
//                                           keeps the old archive and gives the system's reason; without `replace` a
//                                           file that appears just before the last step is never replaced
//   archive_replace_check manifest <work>   core.archive_manifest_not_saved: `studio export --overwrite`; when the new
//                                           manifest is not saved the old one is removed, never before the replace,
//                                           and a new manifest that is in place always stays
// Prints "archive_replace_check: OK <mode>". Offline, 0 USD.
#include <QCoreApplication>

#include <memory>
#include <sstream>

#include "mg_test_main.h"
#include "r6_archive_checks.h"
#include "studio_core.h"

#include "midigenesis/core/platform.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

namespace {
using namespace mg::ws;
namespace fs = std::filesystem;
namespace st = mg::studio;
using mg::platform::SaveStep;

const std::string kOldArchive = "old archive\n";
const std::string kOldManifest = "old manifest\n";

bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

std::size_t entryCount(const fs::path& dir) {
    std::size_t n = 0;
    for (const auto& e : fs::directory_iterator(dir)) n += e.path().empty() ? 0 : 1;
    return n;
}

// A new workspace with two branch heads in <work>/song and an empty <work>/out.
std::shared_ptr<WorkspaceStore> freshStore(const fs::path& work) {
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work / "song", ec);
    fs::create_directories(work / "out", ec);
    auto opened = SqliteWorkspaceStore::open(mg::pathToUtf8(work / "song" / "song.db"));
    if (!opened.ok()) return nullptr;
    std::shared_ptr<WorkspaceStore> store = std::move(opened).take();
    return r6a::buildWorkspace(*store) == 0 ? store : nullptr;
}

int replaceCase(const fs::path& work) {
    const auto store = freshStore(work);
    R6A_CHECK(store != nullptr);
    const fs::path out = work / "out", target = out / "song.mgarchive";
    ArchiveRequest req;
    req.target = mg::pathToUtf8(target);
    req.replace = true;

    // The new archive is complete, the replace fails: the old file is unchanged and nothing else is left.
    r6a::writeAll(target, kOldArchive);
    req.replaceOptions.failAt = SaveStep::Replace;
    auto failed = exportArchive(*store, req, sqliteStoreOpener());
    R6A_CHECK(!failed.ok() && failed.error().code == "ws.archive.io");
    R6A_CHECK(has(failed.error().message, "an existing archive was not changed"));
    R6A_CHECK(r6a::readAll(target) == kOldArchive && entryCount(out) == 1);

    // A real failure on Windows: this process holds the old archive open without sharing its deletion.
    if constexpr (mg::platform::kWindows) {
        req.replaceOptions = {};
        std::ifstream held(target, std::ios::binary);
        R6A_CHECK(held.is_open());
        auto busy = exportArchive(*store, req, sqliteStoreOpener());
        R6A_CHECK(!busy.ok() && busy.error().code == "ws.archive.io");
        // "...could not be replaced: <the system's reason>)"
        const std::string& message = busy.error().message;
        const std::string lead = "(the file could not be replaced: ";
        const std::size_t at = message.find(lead);
        R6A_CHECK(at != std::string::npos && message.size() > at + lead.size() + 1);
        R6A_CHECK(!has(message, mg::pathToUtf8(out)));
        held.close();
        R6A_CHECK(r6a::readAll(target) == kOldArchive && entryCount(out) == 1);
    }

    // The folder flush fails after the replace: the export succeeds with the reason, and the new archive is complete.
    req.replaceOptions = {};
    req.replaceOptions.failAt = SaveStep::FolderFlush;
    auto flush = exportArchive(*store, req, sqliteStoreOpener());
    R6A_CHECK(flush.ok() && !flush->folderNotFlushed.empty() && !has(flush->folderNotFlushed, mg::pathToUtf8(out)));
    R6A_CHECK(inspectArchive(req.target, mg::pathToUtf8(work / "inspect1"), sqliteStoreOpener()).ok());
    R6A_CHECK(entryCount(out) == 1);

    // No fault: replaced, and the report describes the file.
    r6a::writeAll(target, kOldArchive);
    req.replaceOptions = {};
    auto done = exportArchive(*store, req, sqliteStoreOpener());
    R6A_CHECK(done.ok() && done->folderNotFlushed.empty());
    const auto whole = mg::sha256File(req.target);
    R6A_CHECK(whole.ok() && whole->first == done->sha256 && whole->second == done->bytes);
    R6A_CHECK(inspectArchive(req.target, mg::pathToUtf8(work / "inspect2"), sqliteStoreOpener()).ok());
    R6A_CHECK(entryCount(out) == 1);

    // Without `replace`: a file that appears just before the new archive gets its name is never replaced, by the rename
    // and by the hard link (FR-015).
    req.replace = false;
    for (const bool byLink : {false, true}) {
        fs::remove(target);
        req.replaceOptions = {};
        req.replaceOptions.noHardLink = !byLink;
        req.replaceOptions.noExclusiveRename = byLink;
        req.replaceOptions.beforePublish = [&] { r6a::writeAll(target, kOldArchive); };
        const auto late = exportArchive(*store, req, sqliteStoreOpener());
        R6A_CHECK(!late.ok() && late.error().code == "ws.archive.exists");
        R6A_CHECK(r6a::readAll(target) == kOldArchive && entryCount(out) == 1);

        // The name is free: the archive gets it and nothing else is left.
        fs::remove(target);
        req.replaceOptions.beforePublish = {};
        R6A_CHECK(exportArchive(*store, req, sqliteStoreOpener()).ok() && entryCount(out) == 1);
        R6A_CHECK(inspectArchive(req.target, mg::pathToUtf8(work / (byLink ? "inspect4" : "inspect3")), sqliteStoreOpener()).ok());
    }

    // The new archive cannot be flushed: it gets no name (FR-016).
    fs::remove(target);
    req.replaceOptions = {};
    req.replaceOptions.failAt = SaveStep::Flush;
    const auto unflushed = exportArchive(*store, req, sqliteStoreOpener());
    R6A_CHECK(!unflushed.ok() && unflushed.error().code == "ws.archive.io" && entryCount(out) == 0);

    // Neither a rename that never replaces nor hard links: refused before the last step, and nothing is left (FR-019).
    bool reachedLastStep = false;
    req.replaceOptions = {};
    req.replaceOptions.noHardLink = true;
    req.replaceOptions.noExclusiveRename = true;
    req.replaceOptions.beforePublish = [&] { reachedLastStep = true; };
    const auto refused = exportArchive(*store, req, sqliteStoreOpener());
    R6A_CHECK(!refused.ok() && refused.error().code == kArchiveNoSafeName);
    R6A_CHECK(has(refused.error().message, "choose a folder on another disk") && !reachedLastStep && entryCount(out) == 0);
    return 0;
}

struct RunOut {
    int code = -1;
    std::string error, message;
    std::vector<std::string> warnings;
};

int manifestCase(const fs::path& work) {
    const auto store = freshStore(work);
    R6A_CHECK(store != nullptr);
    const fs::path out = work / "out", archive = out / "song.mgarchive", manifest = out / "song.archive.manifest.json";
    st::Host host;
    host.program = "archive_replace_check";
    host.storeOpener = sqliteStoreOpener();
    host.openProject = [store](const std::string&, bool, bool) -> mg::Result<st::ProjectAccess> {
        st::ProjectAccess a;
        a.store = store;
        return a;
    };
    const auto run = [&](const std::string& format, bool overwrite) {
        std::vector<std::string> args = {"studio", "export", "--format", format, "--out", mg::pathToUtf8(out),
                                         "--project", mg::pathToUtf8(work / "song"), "--json"};
        if (overwrite) args.push_back("--overwrite");
        std::ostringstream o, e;
        std::istringstream in;
        RunOut r;
        r.code = st::run(args, host, o, e, in);
        auto j = mg::Json::parse(o.str());
        if (j.ok() && j.value()["error"].isObject()) {
            r.error = j.value()["error"]["code"].asString();
            r.message = j.value()["error"]["message"].asString();
        }
        if (j.ok() && j.value()["warnings"].isArray())
            for (const auto& w : j.value()["warnings"].asArray()) r.warnings.push_back(w.asString());
        return r;
    };
    const auto plantOld = [&] {
        r6a::writeAll(archive, kOldArchive);
        r6a::writeAll(manifest, kOldManifest);
    };
    const std::string notSaved = "the archive was written but its manifest was not";

    // The replace fails: both old files stay (the old manifest is never removed before the replace).
    plantOld();
    host.exportFaults.archiveReplace = SaveStep::Replace;
    RunOut r = run("archive", true);
    R6A_CHECK(r.code == 3 && r.error == "ws.archive.io" && !has(r.message, notSaved));
    R6A_CHECK(r6a::readAll(archive) == kOldArchive && r6a::readAll(manifest) == kOldManifest);

    // The command succeeds with exactly one warning, which names no folder (FR-017).
    const auto onlyWarned = [&](const RunOut& x) {
        return x.code == 0 && x.warnings.size() == 1 && x.warnings[0].rfind("studio.io.folder_flush: ", 0) == 0 &&
               !has(x.warnings[0], mg::pathToUtf8(work));
    };

    // The folder flush fails after the replace: the new manifest is still written and lists the new archive.
    for (const bool overwrite : {true, false}) {
        plantOld();
        if (!overwrite) {
            fs::remove(archive);
            fs::remove(manifest);
        }
        host.exportFaults.archiveReplace = SaveStep::FolderFlush;
        r = run("archive", overwrite);
        R6A_CHECK(onlyWarned(r));
        const auto listed = mg::sha256File(mg::pathToUtf8(archive));
        R6A_CHECK(listed.ok() && has(r6a::readAll(manifest), listed->first));
    }

    // The manifest save fails after the replace: the new archive stays, the old manifest goes.
    plantOld();
    host.exportFaults = {};
    host.exportFaults.manifestSave = SaveStep::Write;
    r = run("archive", true);
    R6A_CHECK(r.code == 3 && r.error == "studio.io.output");
    R6A_CHECK(has(r.message, notSaved) && has(r.message, "the old manifest was removed"));
    R6A_CHECK(r6a::readAll(archive) != kOldArchive && !fs::exists(manifest));
    R6A_CHECK(inspectArchive(mg::pathToUtf8(archive), mg::pathToUtf8(work / "inspect"), sqliteStoreOpener()).ok());

    // A first export has no old manifest to remove, and the message mentions none.
    fs::remove(archive);
    r = run("archive", false);
    R6A_CHECK(r.code == 3 && has(r.message, notSaved) && !has(r.message, "old manifest"));
    R6A_CHECK(fs::exists(archive) && !fs::exists(manifest));

    // The message has file names only and does not say that an original was preserved (FR-013).
    const auto clean = [&](const RunOut& x) {
        return !has(x.message, "original preserved") && !has(x.message, mg::pathToUtf8(work)) && !has(x.message, mg::pathToGenericUtf8(work));
    };
    R6A_CHECK(clean(r));

    // The other formats follow the same rule.
    r6a::writeAll(out / "song.mid.manifest.json", kOldManifest);
    r = run("mid", true);
    R6A_CHECK(r.code == 3 && has(r.message, "the export was written but its manifest was not"));
    R6A_CHECK(fs::exists(out / "song.mid") && !fs::exists(out / "song.mid.manifest.json"));

    // The song file is in place and only its folder was not flushed: the new manifest is written.
    r6a::writeAll(out / "song.mid.manifest.json", kOldManifest);
    host.exportFaults = {};
    host.exportFaults.outputSave = SaveStep::FolderFlush;
    R6A_CHECK(onlyWarned(run("mid", true)));
    const auto song = mg::sha256File(mg::pathToUtf8(out / "song.mid"));
    R6A_CHECK(song.ok() && has(r6a::readAll(out / "song.mid.manifest.json"), song->first));

    // The song file was not saved at all: nothing was replaced, so the old manifest stays.
    r6a::writeAll(out / "song.mid.manifest.json", kOldManifest);
    host.exportFaults.outputSave = SaveStep::Write;
    r = run("mid", true);
    R6A_CHECK(r.code == 3 && r.error == "studio.io.output");
    R6A_CHECK(r6a::readAll(out / "song.mid.manifest.json") == kOldManifest);

    // The new manifest is in place and only its folder was not flushed: it stays and lists the new archive.
    plantOld();
    host.exportFaults = {};
    host.exportFaults.manifestSave = SaveStep::FolderFlush;
    R6A_CHECK(onlyWarned(run("archive", true)));
    const auto flushed = mg::sha256File(mg::pathToUtf8(archive));
    R6A_CHECK(flushed.ok() && has(r6a::readAll(manifest), flushed->first));

    // A real failure on Windows: the old manifest is held open, so it can be neither replaced nor removed.
    if constexpr (mg::platform::kWindows) {
        plantOld();
        host.exportFaults = {};
        {
            std::ifstream hold(manifest, std::ios::binary);
            R6A_CHECK(hold.good());
            r = run("archive", true);
        }
        R6A_CHECK(r.code == 3 && r.error == "studio.io.output" && clean(r));
        R6A_CHECK(has(r.message, notSaved) && has(r.message, "could not be removed and does not describe the new files"));
        R6A_CHECK(r6a::readAll(archive) != kOldArchive && r6a::readAll(manifest) == kOldManifest);
    }

    // No fault: both files are new.
    plantOld();
    host.exportFaults = {};
    r = run("archive", true);
    R6A_CHECK(r.code == 0 && r.warnings.empty());
    const auto whole = mg::sha256File(mg::pathToUtf8(archive));
    R6A_CHECK(whole.ok() && has(r6a::readAll(manifest), whole->first));
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(archive_replace_check, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const std::string mode = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (mode == "replace" && argc == 3) rc = replaceCase(mg::pathFromUtf8(argv[2]));
    else if (mode == "manifest" && argc == 3) rc = manifestCase(mg::pathFromUtf8(argv[2]));
    else std::fprintf(stderr, "usage: archive_replace_check replace|manifest <work>\n");
    if (rc == 0) std::printf("archive_replace_check: OK %s\n", mode.c_str());
    return rc;
}
