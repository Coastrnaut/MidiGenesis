// Restore verification (MG-349). See include/midigenesis/workspace/restore.h and
// specs/349-mg-349-restore-verification/contracts/restore.md.
#include "midigenesis/workspace/restore.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <random>
#include <system_error>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

namespace fs = std::filesystem;

namespace {

void removeQuietly(const fs::path& p) {
    std::error_code ec;
    fs::remove_all(p, ec);
}

Result<BackupManifest> readManifest(const fs::path& dir) {
    std::error_code ec;
    const fs::path mp = dir / kBackupManifestFile;
    const auto size = fs::file_size(mp, ec);
    if (ec) return Result<BackupManifest>::fail("ws.backup.missing", "the backup manifest is missing");
    if (size > kMaxManifestBytes) return Result<BackupManifest>::fail("ws.backup.manifest", "the backup manifest is too large");
    std::ifstream in(mp, std::ios::binary);
    std::string text(static_cast<std::size_t>(size), '\0');
    in.read(text.data(), static_cast<std::streamsize>(text.size()));
    if (static_cast<std::size_t>(in.gcount()) != text.size()) return Result<BackupManifest>::fail("ws.backup.io", "the backup manifest cannot be read");
    return manifestFromJson(text);
}

// Decodes every stored version (envelope and every blob it refers to, hash-verified).
Result<std::size_t> decodeAllVersions(WorkspaceStore& store, const ImportObserver& observer) {
    std::vector<RevisionId> revisions;
    {
        auto rd = store.read();
        if (!rd.ok()) return rd.error();
        auto inv = rd.value()->inventory();
        if (!inv.ok()) return inv.error();
        revisions = inv->revisions;
    }
    auto svc = WorkspaceService::open(store);
    if (!svc.ok()) return Result<std::size_t>::fail("ws.restore.content", "the backup copy does not open as a song workspace (" + svc.error().code + ")");
    std::size_t n = 0;
    if (auto s = reportImport(observer, ImportStep::ReadVersions); !s.ok()) return s.error();
    for (const auto& id : revisions) {
        auto snap = svc->snapshotAt(id.str());
        if (!snap.ok())
            return Result<std::size_t>::fail("ws.restore.content", "a stored version cannot be read completely (" + snap.error().code + ")");
        ++n;
        if (auto s = reportImport(observer, ImportStep::ReadVersions, static_cast<double>(n) / static_cast<double>(revisions.size())); !s.ok())
            return s.error();
    }
    return n;
}

}  // namespace

Result<BackupCheck> verifyBackupForRestore(const std::string& backupDirectory, const StoreOpener& open, const ImportObserver& observer) {
    using R = Result<BackupCheck>;
    if (!open) return R::fail("ws.restore.target", "no store opener");
    const fs::path dir = pathFromUtf8(backupDirectory);
    auto m = readManifest(dir);
    if (!m.ok()) return m.error();
    if (m->snapshot.schemaVersion < 1 || m->snapshot.schemaVersion > kSchemaVersion)
        return R::fail("ws.restore.schema", "the backup was written by schema " + std::to_string(m->snapshot.schemaVersion) +
                                                "; this version of MidiGenesis reads 1.." + std::to_string(kSchemaVersion));
    if (auto s = reportImport(observer, ImportStep::Verify, 0.5); !s.ok()) return s.error();
    auto verified = verifyBackupFolder(backupDirectory, open);
    if (!verified.ok()) return verified.error();
    auto copy = openBackupCopy(pathToUtf8(dir / kBackupDatabaseFile), open);  // MG-1718: an older copy is checked upgraded
    if (!copy.ok()) return R::fail("ws.backup.integrity", "the backup copy cannot be opened (" + copy.error().code + ")");
    auto n = decodeAllVersions(*copy.value().store, observer);
    if (!n.ok()) return n.error();
    return BackupCheck{std::move(verified).take(), n.value()};
}

Result<RestoreReport> restoreBackupAsNewWorkspace(const std::string& backupDirectory, const std::string& targetDirectory,
                                                  const std::string& databaseFileName,
                                                  const StoreOpener& open, std::optional<UtcTime> now, const ImportObserver& observer) {
    using R = Result<RestoreReport>;
    if (targetDirectory.empty()) return R::fail("ws.restore.target", "no target folder was given");
    const fs::path target = pathFromUtf8(targetDirectory).lexically_normal();
    std::error_code ec;
    if (fs::exists(target, ec) || fs::is_symlink(target, ec))
        return R::fail("ws.restore.exists", "the target folder already exists; a restore never overwrites anything");
    const std::string name = pathToUtf8(target.filename());
    if (name.empty() || name.front() == '.') return R::fail("ws.restore.target", "the target folder name is not valid");
    auto check = verifyBackupForRestore(backupDirectory, open, observer);
    if (!check.ok()) return check.error();

    fs::path parent = target.parent_path();
    // MG-1644 FR-004: a failed restore also takes away the parent folders that it made (deepest first, empty ones only).
    struct MadeFolders {
        std::vector<fs::path> paths;
        bool keep = false;
        ~MadeFolders() {
            std::error_code ignored;
            if (!keep)
                for (const auto& p : paths) fs::remove(p, ignored);
        }
    } made;
    for (fs::path p = parent; !p.empty() && !fs::exists(p, ec); p = p.parent_path()) {
        made.paths.push_back(p);
        if (p == p.parent_path()) break;  // a drive that does not exist
    }
    if (!made.paths.empty() && (!fs::create_directories(parent, ec) || ec))
        return R::fail("ws.restore.target", "the target's parent folder cannot be created");
    std::random_device rnd;
    char suffix[16];
    std::snprintf(suffix, sizeof(suffix), "-%08x", static_cast<unsigned>(rnd()));
    const fs::path staging = parent / pathFromUtf8(".restoring-" + name + suffix);
    if (!fs::create_directory(staging, ec) || ec) return R::fail("ws.restore.io", "the restore staging folder cannot be created");

    auto run = [&]() -> Result<RestoreReport> {
        const fs::path src = pathFromUtf8(backupDirectory) / kBackupDatabaseFile;
        if (databaseFileName.empty() || databaseFileName.find_first_of("/\\:") != std::string::npos)
            return Error{"ws.restore.target", "invalid database file name"};
        const fs::path dst = staging / pathFromUtf8(databaseFileName);
        if (auto s = reportImport(observer, ImportStep::Create); !s.ok()) return s.error();
        std::error_code cec;
        if (!fs::copy_file(src, dst, fs::copy_options::none, cec) || cec)
            return Error{"ws.restore.io", "the backup copy could not be copied into the new folder"};
        auto hash = sha256File(pathToUtf8(dst));
        if (!hash.ok() || hash->first != check->manifest.fileSha256 || hash->second != check->manifest.fileBytes)
            return Error{"ws.backup.hash", "the copied file does not match the verified backup"};
        if (auto s = reportImport(observer, ImportStep::Create, 0.5); !s.ok()) return s.error();
        RestoreReport report;
        report.manifest = check->manifest;
        report.versionsChecked = check->versionsChecked;
        {
            auto store = open(pathToUtf8(dst), false);
            if (!store.ok()) return store.error();
            auto svc = WorkspaceService::open(*store.value());
            if (!svc.ok()) return svc.error();
            auto w = store.value()->read();
            if (!w.ok()) return w.error();
            auto ws = w.value()->workspace();
            if (!ws.ok()) return ws.error();
            const std::string subject = ws.value() ? ws.value()->id.str() : std::string();
            w.value().reset();
            auto evtId = processIdGenerator().next<IdKind::Event>();
            if (!evtId.ok()) return evtId.error();
            Json payload = Json::object();
            payload["actor"] = Json("system");
            payload["backup"] = Json(check->manifest.backupId);
            payload["backupCreatedAt"] = Json(formatUtc(check->manifest.createdAt));
            {
                auto tx = store.value()->write();
                if (!tx.ok()) return tx.error();
                EventRecord ev{evtId.value(), "workspace.restored", subject.empty() ? std::optional<std::string>() : subject, payload.dump(),
                               now.value_or(utcNow())};
                if (auto s = tx.value()->appendEvent(ev); !s.ok()) return s.error();
                if (auto s = tx.value()->commit(); !s.ok()) return s.error();
            }
            auto problems = store.value()->integrityProblems();
            if (!problems.ok()) return problems.error();
            if (!problems->empty()) return Error{"ws.backup.integrity", "the restored workspace failed its integrity check"};
            auto head = svc->snapshot("main");
            if (head.ok()) report.head = head->revision.id.str();
        }  // closed before publishing
        return report;
    };
    auto report = run();
    if (!report.ok()) {
        removeQuietly(staging);
        return report.error();
    }
    fs::rename(staging, target, ec);
    if (ec) {
        removeQuietly(staging);
        return R::fail("ws.restore.io", "the restored workspace could not be published");
    }
    made.keep = true;
    report->targetDirectory = pathToUtf8(target);
    return report;
}

}  // namespace mg::ws
