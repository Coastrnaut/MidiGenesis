// midigenesis_ws studio ... (MG-662, R6-061): the persistent host of the Qt-free studio command family. The command
// table, envelope and exit codes live in mg_studio_cli (src/cli/studio_core.*); this file only injects the persistent
// SQLite store:
//   read commands   the database opened read-only, without the project lock (never migrates, never writes)
//   write commands  the project lock (refused with ws.cli.in_use while another session holds it) and the health guard
//   --dry-run       a byte copy of the committed database (and its write-ahead journal) in a scratch folder under the
//                   system temp directory, opened there and deleted afterwards; SQLite never opens the project itself,
//                   so every project file keeps its bytes (refused with ws.cli.in_use while a writer holds the lock)
// No network, no GUI.
#include "studio_host.h"

#include <filesystem>
#include <optional>
#include <random>
#include <sstream>

#include "midigenesis/core/fs.h"
#include "midigenesis/workspace/health.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

namespace mg::wscli {

namespace fs = std::filesystem;
using namespace mg::ws;

namespace {

const char* kStudioAppVersion = "midigenesis_ws " MIDIGENESIS_VERSION;

std::string dbPathOf(const std::string& dir) { return pathToUtf8(pathFromUtf8(dir) / kDatabaseFileName); }

Status checkProjectDir(const std::string& dir) {
    std::error_code ec;
    const fs::path p = pathFromUtf8(dir);
    if (!fs::is_directory(p, ec)) return Status::fail("ws.cli.not_found", "'" + dir + "' is not a directory; pass a song workspace directory");
    if (!fs::is_regular_file(p / kDatabaseFileName, ec))
        return Status::fail("ws.cli.not_workspace", "'" + dir + "' holds no song workspace; nothing was created");
    return okStatus();
}

Result<std::unique_ptr<SqliteWorkspaceStore>> openReadOnlyStore(const std::string& dbPath) {
    SqliteOptions o;
    o.readOnly = true;
    return SqliteWorkspaceStore::open(dbPath, o);
}

struct ScratchDir {
    fs::path path;
    ~ScratchDir() {
        std::error_code ec;
        if (!path.empty()) fs::remove_all(path, ec);
    }
};

struct DryHold {
    ScratchDir scratch;  // declared first: removed after the store is closed
    std::unique_ptr<SqliteWorkspaceStore> store;
};

struct WriteHold {
    OpenedWorkspace opened;  // store closes before the lock is released (member order: guard first, then opened)
    std::unique_ptr<HealthGuardedStore> guard;
    ~WriteHold() { guard.reset(); }
};

std::optional<std::uint64_t> freeBytesAt(const std::string& dir) {
    std::error_code ec;
    const auto info = fs::space(pathFromUtf8(dir), ec);
    if (ec) return std::nullopt;
    return static_cast<std::uint64_t>(info.available);
}

Result<studio::ProjectAccess> openStudioProject(const std::string& dir, bool write, bool dryRun) {
    using R = Result<studio::ProjectAccess>;
    if (auto s = checkProjectDir(dir); !s.ok()) return s.error();
    studio::ProjectAccess access;
    if (dryRun) {
        // A byte copy of the committed files (database and write-ahead journal, never the shared-memory index) into a
        // scratch folder: the project is never opened by SQLite, so no project file changes. The copy is consistent
        // only while no writer runs, so the lock is probed before and after copying; a held lock refuses the dry run
        // with ws.cli.in_use (exit 7), as the real write would be refused.
        auto refuseHeld = [&]() -> std::optional<Error> {
            auto probe = probeLock(dir);
            if (!probe.ok()) return probe.error();
            if (probe->held)
                return Error{"ws.cli.in_use", "the workspace is open in another session; the dry run needs a quiet copy and nothing was changed"};
            return std::nullopt;
        };
        if (auto held = refuseHeld()) return *held;
        auto dry = std::make_shared<DryHold>();
        std::random_device rd;
        std::ostringstream name;
        name << "mg-studio-dry-" << std::hex << rd() << rd();
        std::error_code ec;
        dry->scratch.path = fs::temp_directory_path(ec) / name.str();
        if (ec || !fs::create_directories(dry->scratch.path, ec))
            return R::fail("studio.io.scratch", "cannot create the dry-run scratch folder in the temp directory; nothing was changed");
        const fs::path db = pathFromUtf8(dir) / kDatabaseFileName;
        const fs::path copy = dry->scratch.path / kDatabaseFileName;
        fs::copy_file(db, copy, ec);
        if (ec) return R::fail("studio.io.scratch", "cannot copy the workspace for the dry run: " + ec.message() + "; nothing was changed");
        fs::path wal = db;
        wal += "-wal";
        if (fs::exists(wal, ec)) {
            fs::path walCopy = copy;
            walCopy += "-wal";
            fs::copy_file(wal, walCopy, ec);
            if (ec) return R::fail("studio.io.scratch", "cannot copy the workspace journal for the dry run; nothing was changed");
        }
        if (auto held = refuseHeld()) return *held;
        auto rw = SqliteWorkspaceStore::open(pathToUtf8(copy));
        if (!rw.ok()) return rw.error();
        dry->store = std::move(rw).take();
        access.store = std::shared_ptr<WorkspaceStore>(dry, dry->store.get());
        access.hold = dry;
        return access;
    }
    if (!write) {
        auto ro = openReadOnlyStore(dbPathOf(dir));
        if (!ro.ok()) {
            Error e = ro.error();
            e.message += " (opened read-only without the project lock; nothing was changed)";
            return e;
        }
        access.store = std::shared_ptr<WorkspaceStore>(std::move(ro).take());
        return access;
    }
    auto opened = openWorkspaceDirectory(dir, kStudioAppVersion);
    if (!opened.ok()) return opened.error();
    if (opened->readOnly)
        return R::fail("ws.cli.in_use", "the workspace is open in another session; nothing was written. Close it there and run the command again");
    auto hold = std::make_shared<WriteHold>();
    hold->opened = std::move(opened).take();
    hold->guard = std::make_unique<HealthGuardedStore>(*hold->opened.store, [dir] { return freeBytesAt(dir); }, kDefaultMinFreeBytes);
    auto problems = hold->opened.store->integrityProblems();
    const IntegrityState integrity =
        !problems.ok() ? IntegrityState::Unknown : problems->empty() ? IntegrityState::Ok : IntegrityState::Problems;
    if (auto refusal = hold->guard->recheck(integrity); !refusal.ok()) return refusal.error();
    // Non-owning store pointer: the hold owns guard, store and lock.
    access.store = std::shared_ptr<WorkspaceStore>(hold, hold->guard.get());
    access.hold = hold;
    return access;
}

}  // namespace

const studio::Host& studioHost() {
    static const studio::Host host = [] {
        studio::Host h;
        h.program = "midigenesis_ws";
        h.openProject = openStudioProject;
        h.storeOpener = sqliteStoreOpener();  // MG-691: portable archive of the project
        return h;
    }();
    return host;
}

}  // namespace mg::wscli
