// Restore verification (MG-349). See include/midigenesis/workspace/restore.h and
// specs/349-mg-349-restore-verification/contracts/restore.md.
#include "midigenesis/workspace/restore.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <random>
#include <system_error>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/migration_safety.h"
#include "midigenesis/workspace/private_present.h"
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

// True when `path` is `folder` or lies inside it (links and letter case resolved as far as the path exists).
bool insideFolder(const fs::path& path, const fs::path& folder) {
    std::error_code ec;
    const fs::path a = fs::weakly_canonical(path, ec);
    if (ec) return false;
    const fs::path b = fs::weakly_canonical(folder, ec);
    if (ec) return false;
    const auto [end, rest] = std::mismatch(b.begin(), b.end(), a.begin(), a.end());
    (void)rest;
    return end == b.end();
}

// The new folder of a restore: a free place with a plain name, never inside the copy that is restored.
Status checkTarget(const std::string& sourceDirectory, const std::string& targetDirectory) {
    if (targetDirectory.empty()) return Status::fail("ws.restore.target", "no target folder was given");
    const fs::path target = pathFromUtf8(targetDirectory).lexically_normal();
    std::error_code ec;
    if (fs::exists(target, ec) || fs::is_symlink(target, ec))
        return Status::fail("ws.restore.exists", "the target folder already exists; a restore never overwrites anything");
    const std::string name = pathToUtf8(target.filename());
    if (name.empty() || name.front() == '.') return Status::fail("ws.restore.target", "the target folder name is not valid");
    if (insideFolder(target, pathFromUtf8(sourceDirectory)))
        return Status::fail("ws.restore.target", "the target folder lies inside the copy that is restored; choose a place outside it");
    return okStatus();
}

// MG-1394: is this the folder of a copy made before a file upgrade (its manifest names that schema)?
bool isMigrationCopy(const fs::path& dir) {
    std::error_code ec;
    const fs::path manifest = dir / kMigrationBackupManifestFile;
    const auto size = fs::file_size(manifest, ec);
    if (ec || size > kMaxMigrationManifestBytes) return false;
    std::ifstream in(manifest, std::ios::binary);
    std::string text(static_cast<std::size_t>(size), '\0');
    in.read(text.data(), static_cast<std::streamsize>(text.size()));
    auto j = Json::parse(text);
    return j.ok() && j.value().isObject() && j.value()["schema"].isString() && j.value()["schema"].asString() == kMigrationBackupSchema;
}

// MG-1394: the checks of verifyBackupForRestore for a copy made before a file upgrade. Never writes the copy.
Result<BackupCheck> verifyMigrationCopyForRestore(const std::string& directory, const StoreOpener& open, const ImportObserver& observer) {
    using R = Result<BackupCheck>;
    if (!open) return R::fail("ws.restore.target", "no store opener");
    auto m = verifyMigrationBackupFolder(directory);
    if (!m.ok()) return m.error();
    if (m->fromVersion > kSchemaVersion)
        return R::fail("ws.restore.schema", "the copy has file version " + std::to_string(m->fromVersion) +
                                                "; this version of MidiGenesis reads 1.." + std::to_string(kSchemaVersion));
    if (auto s = reportImport(observer, ImportStep::Verify, 0.5); !s.ok()) return s.error();
    auto copy = openBackupCopy(pathToUtf8(pathFromUtf8(directory) / kMigrationBackupDatabaseFile), open);
    if (!copy.ok()) return R::fail("ws.backup.integrity", "the copy cannot be opened (" + copy.error().code + ")");
    if ((copy->upgradedFrom > 0 ? copy->upgradedFrom : kSchemaVersion) != m->fromVersion)
        return R::fail("ws.migration.manifest", "the copy's file version is not the one in its manifest");
    auto problems = copy->store->integrityProblems();
    if (!problems.ok()) return problems.error();
    if (!problems->empty()) return R::fail("ws.backup.integrity", "the copy failed its integrity check");
    auto n = decodeAllVersions(*copy->store, observer);
    if (!n.ok()) return n.error();
    BackupCheck check;
    check.versionsChecked = n.value();
    check.manifest.backupId = m->id;
    check.manifest.createdAt = m->createdAt;
    check.manifest.fileSha256 = m->fileSha256;
    check.manifest.fileBytes = m->fileBytes;
    check.manifest.snapshot.schemaVersion = m->fromVersion;
    auto reader = copy->store->read();
    if (!reader.ok()) return reader.error();
    auto song = reader.value()->workspace();
    if (!song.ok()) return song.error();
    if (song.value()) check.manifest.snapshot.workspaceId = song.value()->id.str();
    return check;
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

namespace {

// Copies the checked file into a staging folder next to the target, opens it there (its upgrade, if it needs one, runs in
// the staging folder), records the restore and publishes by renaming.
Result<RestoreReport> createRestoredWorkspace(const std::string& sourceDirectory, const std::string& targetDirectory,
                                              const std::string& databaseFileName, const BackupCheck& check, bool upgradeCopy,
                                              const StoreOpener& open, std::optional<UtcTime> now, const ImportObserver& observer) {
    using R = Result<RestoreReport>;
    const fs::path target = pathFromUtf8(targetDirectory).lexically_normal();
    const std::string name = pathToUtf8(target.filename());
    std::error_code ec;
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
        const fs::path src = pathFromUtf8(sourceDirectory) / kBackupDatabaseFile;
        if (databaseFileName.empty() || databaseFileName.find_first_of("/\\:") != std::string::npos)
            return Error{"ws.restore.target", "invalid database file name"};
        const fs::path dst = staging / pathFromUtf8(databaseFileName);
        if (auto s = reportImport(observer, ImportStep::Create); !s.ok()) return s.error();
        std::error_code cec;
        if (!fs::copy_file(src, dst, fs::copy_options::none, cec) || cec)
            return Error{"ws.restore.io", "the backup copy could not be copied into the new folder"};
        auto hash = sha256File(pathToUtf8(dst));
        if (!hash.ok() || hash->first != check.manifest.fileSha256 || hash->second != check.manifest.fileBytes)
            return Error{"ws.backup.hash", "the copied file does not match the verified backup"};
        if (auto s = reportImport(observer, ImportStep::Create, 0.5); !s.ok()) return s.error();
        RestoreReport report;
        report.manifest = check.manifest;
        report.versionsChecked = check.versionsChecked;
        {
            auto store = open(pathToUtf8(dst), false);
            if (!store.ok()) return store.error();
            auto svc = WorkspaceService::open(*store.value());
            if (!svc.ok()) return svc.error();
            auto w = store.value()->read();
            if (!w.ok()) return w.error();
            auto ws = w.value()->workspace();
            if (!ws.ok()) return ws.error();
            if (!ws.value()) return Error{"ws.backup.integrity", "the restored workspace failed its integrity check"};  // MG-4303: the closing is found by its identity
            const std::string subject = ws.value()->id.str();
            w.value().reset();
            auto evtId = processIdGenerator().next<IdKind::Event>();
            if (!evtId.ok()) return evtId.error();
            Json payload = Json::object();
            payload["actor"] = Json("system");
            payload["backup"] = Json(check.manifest.backupId);
            payload["backupCreatedAt"] = Json(formatUtc(check.manifest.createdAt));
            payload[kPrivateMarksOpenField] = Json(true);  // MG-4303: closed to AI until takeMarksOfOriginal has compared it with its original, or the person opens it
            if (upgradeCopy) payload["fromFileVersion"] = Json(check.manifest.snapshot.schemaVersion);
            {
                auto tx = store.value()->write();
                if (!tx.ok()) return tx.error();
                EventRecord ev{evtId.value(), kWorkspaceRestoredEvent, subject, payload.dump(),
                               now.value_or(utcNow())};
                if (auto s = tx.value()->appendEvent(ev); !s.ok()) return s.error();
                // The person opened the song this copy was made from although a history record is damaged; the copy is asked about anew.
                if (const auto opened = tx.value()->viewPreference(kDamagedOpenScope, kDamagedOpenKey); !opened.ok() || (opened.value() && !opened.value()->empty()))
                    if (auto s = tx.value()->putViewPreference(kDamagedOpenScope, kDamagedOpenKey, "", ev.createdAt); !s.ok()) return s.error();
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
    if (const auto s = platform::renameFolder(staging, target); !s.ok()) {  // MG-5245
        removeQuietly(staging);
        return R::fail("ws.restore.io", "the restored workspace could not be finished: " + s.error().message);
    }
    made.keep = true;
    report->targetDirectory = pathToUtf8(target);
    return report;
}

}  // namespace

Result<RestoreReport> restoreBackupAsNewWorkspace(const std::string& backupDirectory, const std::string& targetDirectory,
                                                  const std::string& databaseFileName,
                                                  const StoreOpener& open, std::optional<UtcTime> now, const ImportObserver& observer) {
    if (auto s = checkTarget(backupDirectory, targetDirectory); !s.ok()) return s.error();
    auto check = verifyBackupForRestore(backupDirectory, open, observer);
    if (!check.ok()) return check.error();
    return createRestoredWorkspace(backupDirectory, targetDirectory, databaseFileName, check.value(), false, open, now, observer);
}

Result<RestoreReport> restoreCopyAsNewWorkspace(const std::string& copyDirectory, const std::string& targetDirectory,
                                                const std::string& databaseFileName,
                                                const StoreOpener& open, std::optional<UtcTime> now, const ImportObserver& observer) {
    if (!isMigrationCopy(pathFromUtf8(copyDirectory)))
        return restoreBackupAsNewWorkspace(copyDirectory, targetDirectory, databaseFileName, open, now, observer);
    if (auto s = checkTarget(copyDirectory, targetDirectory); !s.ok()) return s.error();
    auto check = verifyMigrationCopyForRestore(copyDirectory, open, observer);
    if (!check.ok()) return check.error();
    return createRestoredWorkspace(copyDirectory, targetDirectory, databaseFileName, check.value(), true, open, now, observer);
}

}  // namespace mg::ws
