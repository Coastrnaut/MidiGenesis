// MG-1641 backlog.cap_0229.ac06_salvage_lists_damaged_versions: salvage restore of a song with two damaged versions (main #4
// and the alternative's second version) makes a new song from the six intact versions, lists the two lost ones with
// their branch and code, forks the alternative again from the copy of #3 (its fork point #4 is lost) and says so, keeps
// the source file unchanged and puts no folder text in the report or the event. Refusals: nothing intact, a source that
// does not open, an existing target; a kept track lock stays. Any change is carried: a lost unlock before an edit, a restore
// that cleared a lock and changed the notes, versions that differ only in constraints or a region lock; a version equal to
// the one before it is named, not counted as saved; a branch without an intact ancestor starts from the empty first version; a
// merge keeps its first parent; a version whose own row is gone is named or, when nothing names it, counted; the stored report equals the returned one, also with 200 lost versions. Strict restore
// refuses the same damage, and both refuse a target in the folder of the backup, by any path. Real SQLite files (QtSql for the damage); nothing is sent.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/restore.h"
#include "midigenesis/workspace/salvage_restore.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }
QByteArray sha(const QString& p) {
    QFile f(p);
    return f.open(QIODevice::ReadOnly) ? QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256).toHex() : QByteArray();
}

mg::Composition scoreWith(int pitch, bool lockLead = false) {
    mg::Composition c;
    c.title = "Salvage";
    mg::Track t;
    t.id = 1;
    t.name = "Lead";
    t.locked = lockLead;
    mg::Note n;
    n.id = 2;
    n.duration = 480;
    n.pitch = pitch;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    c.nextId = 3;
    return c;
}

std::string commitScore(WorkspaceService& svc, const std::string& branch, const mg::Composition& c, ChangeKind kind = ChangeKind::ManualEdit) {
    auto head = svc.snapshot(branch);
    if (!head.ok()) return {};
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = head->token.str();
    r.proposed = envelopeFromScore(c).value();
    r.kind = kind;
    r.reason = "pitch " + std::to_string(c.tracks[0].notes[0].pitch);
    auto done = svc.commit(r, Actor::cli(true, CliDriver::Person));
    if (!done.ok()) qWarning("commit refused: %s %s", done.error().code.c_str(), done.error().message.c_str());
    return done.ok() ? done->revision.str() : std::string();
}

// Flips the last byte of the stored envelope of each named version.
bool damage(const QString& db, const std::vector<std::string>& envelopeHashes) {
    bool ok = true;
    {
        QSqlDatabase c = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg1641_damage"));
        c.setDatabaseName(db);
        ok = c.open();
        for (const auto& h : envelopeHashes) {
            QSqlQuery get(c);
            ok = ok && get.exec(QStringLiteral("SELECT data FROM blobs WHERE hash = '%1'").arg(QString::fromStdString(h))) && get.next();
            if (!ok) break;
            QByteArray data = get.value(0).toByteArray();
            get.finish();
            data[data.size() - 1] = static_cast<char>(data[data.size() - 1] ^ 0x01);
            QSqlQuery q(c);
            q.prepare(QStringLiteral("UPDATE blobs SET data = ? WHERE hash = ?"));
            q.addBindValue(data);
            q.addBindValue(QString::fromStdString(h));
            ok = ok && q.exec();
            q.finish();
        }
        c.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg1641_damage"));
    return ok;
}

// Runs statements on a closed song, as a damaged disk or a foreign program would leave it.
bool alter(const QString& db, const QStringList& statements) {
    bool ok = true;
    {
        QSqlDatabase c = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg1641_alter"));
        c.setDatabaseName(db);
        ok = c.open();
        for (const QString& sql : statements) {
            QSqlQuery q(c);
            ok = ok && q.exec(sql);
            if (!ok) qWarning("%s: %s", qPrintable(sql), qPrintable(q.lastError().text()));
            q.finish();
        }
        c.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg1641_alter"));
    return ok;
}
// The version's own row is gone; with `record`, what the history wrote about it is gone too.
QStringList goneRow(const std::string& id, bool record) {
    const QString v = QString::fromStdString(id);
    QStringList out{QStringLiteral("PRAGMA foreign_keys=OFF"), QStringLiteral("DELETE FROM revision_parents WHERE revision_id = '%1'").arg(v),
                    QStringLiteral("DELETE FROM revisions WHERE id = '%1'").arg(v)};
    if (record) out << QStringLiteral("DELETE FROM events WHERE kind = 'revision.committed' AND subject = '%1'").arg(v);
    return out;
}

// A second way to a folder: a junction on Windows, which needs no special right, a symbolic link elsewhere.
bool linkFolder(const QString& folder, const QString& link) {
#ifdef _WIN32
    return QProcess::execute(QStringLiteral("cmd"), {QStringLiteral("/c"), QStringLiteral("mklink"), QStringLiteral("/J"), QDir::toNativeSeparators(link),
                                                     QDir::toNativeSeparators(folder)}) == 0;
#else
    return QFile::link(folder, link);
#endif
}
bool removeLink(const QString& link) {
    std::error_code ec;
    return std::filesystem::remove(std::filesystem::path(link.toStdU16String()), ec) && !ec;  // the link only, never what it leads to
}

// A song on disk that a case fills; `salvage` damages the versions named (after closing it) and salvages it.
struct Song {
    QString dir;
    std::unique_ptr<WorkspaceStore> store;
    std::optional<WorkspaceService> svc;
    explicit Song(const QString& d) : dir(d) {
        QDir().mkpath(dir);
        store = SqliteWorkspaceStore::open(u8(dir + QStringLiteral("/song.db"))).take();
        svc.emplace(WorkspaceService::create(*store, "Salvage me").take());
    }
    std::string add(const mg::Composition& c, ChangeKind kind = ChangeKind::ManualEdit, const std::string& branch = "main") {
        return commitScore(*svc, branch, c, kind);
    }
    std::string first() { return svc->snapshot("main")->revision.id.str(); }
    std::string hash(const std::string& id) { return svc->snapshotAt(id)->revision.envelopeHash; }
    mg::Result<SalvageReport> salvage(const std::vector<std::string>& lost, const QStringList& statements = {}) {
        std::vector<std::string> hashes;
        for (const auto& id : lost) hashes.push_back(hash(id));
        if (!store->checkpointJournal(JournalCheckpointMode::Truncate).ok()) return mg::Error{"test", "checkpoint"};
        svc.reset();
        store.reset();
        if (!damage(dir + QStringLiteral("/song.db"), hashes)) return mg::Error{"test", "damage"};
        if (!statements.isEmpty() && !alter(dir + QStringLiteral("/song.db"), statements)) return mg::Error{"test", "alter"};
        return salvageAsNewWorkspace(u8(dir + QStringLiteral("/song.db")), u8(dir + QStringLiteral("-new")), "song.db", sqliteStoreOpener());
    }
};
// The new song, opened again: the content hashes of a branch, oldest first, without the new song's empty first version.
struct Salvaged {
    std::unique_ptr<WorkspaceStore> store;
    std::optional<WorkspaceService> svc;
    explicit Salvaged(const Song& s) {
        store = SqliteWorkspaceStore::open(u8(s.dir + QStringLiteral("-new/song.db"))).take();
        svc.emplace(WorkspaceService::open(*store).take());
    }
    std::vector<std::string> hashes(const std::string& branch) {
        std::vector<std::string> out;
        const auto h = svc->history(branch, 1000);
        for (auto it = h->rbegin(); it != h->rend(); ++it)
            if (it->record.sequence != 1) out.push_back(svc->snapshotAt(it->record.id.str())->revision.envelopeHash);
        return out;
    }
};
bool adds(const SalvageReport& r) { return r.saved + r.sameAsBefore.size() + r.lost == r.total && r.lost == r.lostVersions.size(); }
#define SALVAGED(r) QVERIFY2((r).ok(), (r).ok() ? "" : ((r).error().code + " " + (r).error().message).c_str())

}  // namespace

class TestSalvageRestore : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;
    QString song(const char* name) { return tmp_.filePath(QStringLiteral("cases/") + QLatin1String(name)); }
    QString damaged_;
    std::map<int, std::string> mainIds_, mainScore_;  // main version n (1..6) -> id, score hash
    std::string altFirstScore_;

private slots:
    void initTestCase() {
        QVERIFY(tmp_.isValid());
        const QString db = tmp_.filePath(QStringLiteral("song/song.db"));
        QVERIFY(QDir().mkpath(tmp_.filePath(QStringLiteral("song"))));
        std::vector<std::string> toDamage;
        {
            auto store = SqliteWorkspaceStore::open(u8(db));
            QVERIFY(store.ok());
            auto svc = WorkspaceService::create(*store.value(), "Salvage me");
            QVERIFY(svc.ok());
            mainIds_[1] = svc->snapshot("main")->revision.id.str();
            for (int n = 2; n <= 6; ++n) {
                mainIds_[n] = n == 6 ? commitScore(svc.value(), "main", scoreWith(65, true), ChangeKind::LockChange)  // #6 locks the lead
                                  : commitScore(svc.value(), "main", scoreWith(60 + n));
                QVERIFY(!mainIds_[n].empty());
                if (n == 4) QVERIFY(svc->createBranch("alternative", BranchKind::Draft, mainIds_[4], Actor::user()).ok());
            }
            for (int n = 1; n <= 6; ++n) mainScore_[n] = svc->snapshotAt(mainIds_[n])->revision.scoreHash;
            const std::string alt1 = commitScore(svc.value(), "alternative", scoreWith(80));
            const std::string alt2 = commitScore(svc.value(), "alternative", scoreWith(81));
            QVERIFY(!alt1.empty() && !alt2.empty());
            altFirstScore_ = svc->snapshotAt(alt1)->revision.scoreHash;
            toDamage = {svc->snapshotAt(mainIds_[4])->revision.envelopeHash, svc->snapshotAt(alt2)->revision.envelopeHash};
            QVERIFY(store.value()->checkpointJournal(JournalCheckpointMode::Truncate).ok());
        }
        damaged_ = tmp_.filePath(QStringLiteral("damaged/song.db"));
        QVERIFY(QDir().mkpath(tmp_.filePath(QStringLiteral("damaged"))));
        QVERIFY(QFile::copy(db, damaged_));
        QVERIFY(damage(damaged_, toDamage));
    }

    // Strict restore, the default, refuses a damaged version and makes nothing; the undamaged backup is restored as before.
    void strictRefusesDamage() {
        Song s(song("strict"));
        const std::string two = s.add(scoreWith(61));
        QVERIFY(!s.add(scoreWith(62)).empty());
        BackupRequest request;
        request.root = u8(song("backups"));
        const auto backup = createBackup(*s.store, request, sqliteStoreOpener());
        SALVAGED(backup);
        const std::string good = u8(song("strict-good")), bad = u8(song("strict-bad"));
        SALVAGED(restoreBackupAsNewWorkspace(backup->directory, good, "song.db", sqliteStoreOpener()));
        const QString copy = QString::fromStdString(backup->directory) + QStringLiteral("/") + QLatin1String(kBackupDatabaseFile);
        QVERIFY(damage(copy, {s.hash(two)}));
        const QByteArray before = sha(copy);
        const auto refused = restoreBackupAsNewWorkspace(backup->directory, bad, "song.db", sqliteStoreOpener());
        QVERIFY(!refused.ok());
        qInfo("strict restore: %s", refused.error().code.c_str());
        QVERIFY(!QFileInfo::exists(QString::fromStdString(bad)));
        // Salvage reads the changed backup and says that it is not the file that was backed up.
        const auto kept = salvageAsNewWorkspace(u8(copy), bad, "song.db", sqliteStoreOpener());
        SALVAGED(kept);
        QVERIFY(kept->fingerprintMismatch && kept->lost == 1 && kept->saved == 2);
        QCOMPARE(sha(copy), before);
    }

    // The new song never lies in the folder of the backup: a backup folder holds its two files and nothing else.
    void targetInsideTheBackupIsRefused() {
        Song s(song("inside"));
        QVERIFY(!s.add(scoreWith(61)).empty());
        BackupRequest request;
        request.root = u8(song("inside-backups"));
        const auto backup = createBackup(*s.store, request, sqliteStoreOpener());
        SALVAGED(backup);
        const QString folder = QString::fromStdString(backup->directory), link = song("inside-link");
        const std::string file = u8(folder + QStringLiteral("/") + QLatin1String(kBackupDatabaseFile));
        const QStringList before = QDir(folder).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot);
        QVERIFY(linkFolder(folder, link));
        const QString was = QDir::currentPath();
        QVERIFY(QDir::setCurrent(QFileInfo(folder).absolutePath()));  // the folder that holds the backup folder
        const QString relative = QFileInfo(folder).fileName();
        for (const QString& target : {folder + QStringLiteral("/new"), relative + QStringLiteral("/new"),
                                      QStringLiteral("other/../") + relative + QStringLiteral("/new"), link + QStringLiteral("/new")}) {
            const auto r = salvageAsNewWorkspace(file, u8(target), "song.db", sqliteStoreOpener());
            QVERIFY2(!r.ok() && r.error().code == "ws.restore.target", qPrintable(target));
        }
        // The backup named by a relative path, and through the link.
        const std::string leaf = "/" + std::string(kBackupDatabaseFile);
        for (const std::string& source : {u8(relative) + leaf, u8(link) + leaf}) {
            const auto r = salvageAsNewWorkspace(source, u8(folder + QStringLiteral("/new")), "song.db", sqliteStoreOpener());
            QVERIFY2(!r.ok() && r.error().code == "ws.restore.target", source.c_str());
        }
#ifdef _WIN32
        // The same folder named through this computer's own network share, on either side.
        const QString share = QStringLiteral("//localhost/") + folder.at(0) + QStringLiteral("$") + folder.mid(2);
        if (folder.at(1) == QLatin1Char(':') && QFileInfo::exists(share)) {
            for (const auto& [source, target] : {std::pair{file, u8(share + QStringLiteral("/new"))}, std::pair{u8(share) + leaf, u8(folder + QStringLiteral("/new"))}}) {
                const auto r = salvageAsNewWorkspace(source, target, "song.db", sqliteStoreOpener());
                QVERIFY2(!r.ok() && r.error().code == "ws.restore.target", target.c_str());
            }
            qInfo("the network share of this computer was tried");
        } else {
            qInfo("this computer's own network share can't be reached: not tried");
        }
#endif
        QCOMPARE(QDir(folder).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot), before);
        QVERIFY(verifyBackupFolder(backup->directory, sqliteStoreOpener()).ok());
        // Beside it is a good place, also by a relative path.
        const auto beside = salvageAsNewWorkspace(u8(relative) + leaf, "beside", "song.db", sqliteStoreOpener());
        const bool made = beside.ok() && QFileInfo::exists(QStringLiteral("beside/song.db"));
        QVERIFY(QDir::setCurrent(was));
        QVERIFY2(made, beside.ok() ? "" : beside.error().message.c_str());
        QVERIFY(removeLink(link));
    }

    // The version that unlocked the lead is lost, so the next one clears a lock and changes the locked notes at once.
    void lostUnlock() {
        Song s(song("unlock"));
        const std::string locked = s.add(scoreWith(60, true), ChangeKind::LockChange);  // a new track that is locked
        const std::string unlocked = s.add(scoreWith(60), ChangeKind::LockChange);
        const std::string edited = s.add(scoreWith(64));
        QVERIFY(!locked.empty() && !unlocked.empty() && !edited.empty());
        const std::vector<std::string> want{s.hash(locked), s.hash(edited)};
        const auto r = s.salvage({unlocked});
        SALVAGED(r);
        QVERIFY(adds(r.value()) && r->saved == 3 && r->lost == 1);
        QCOMPARE(r->lostVersions[0].sourceId, unlocked);
        QCOMPARE(Salvaged(s).hashes("main"), want);
    }

    // A restore by the command line's override cleared a lock and changed the notes in one version.
    void restoreThatClearsAndChanges() {
        Song s(song("restore"));
        const std::string old = s.add(scoreWith(61));
        const std::string newer = s.add(scoreWith(62));
        const std::string lock = s.add(scoreWith(62, true), ChangeKind::LockChange);
        QVERIFY(!old.empty() && !newer.empty() && !lock.empty());
        const auto back = s.svc->restore("main", s.svc->snapshot("main")->token.str(), old, ChangeKind::Restore, "back", Actor::cli(true));
        SALVAGED(back);
        const std::vector<std::string> want{s.hash(old), s.hash(newer), s.hash(lock), s.hash(old)};
        const auto r = s.salvage({});
        SALVAGED(r);
        QVERIFY(adds(r.value()) && r->saved == 5 && r->lost == 0 && r->sameAsBefore.empty());
        QCOMPARE(Salvaged(s).hashes("main"), want);
    }

    void equalVersionsAreNamed() {
        Song s(song("equal"));
        const std::string a = s.add(scoreWith(61));
        const std::string between = s.add(scoreWith(62));
        const auto back = s.svc->restore("main", s.svc->snapshot("main")->token.str(), a, ChangeKind::Restore, "back", Actor::user());
        SALVAGED(back);
        // Only the constraints differ, then only a region lock.
        const auto only = [&](RevisionEnvelope proposed, ChangeKind kind) {
            ChangeRequest q;
            q.branch = "main";
            q.baseToken = s.svc->snapshot("main")->token.str();
            q.proposed = std::move(proposed);
            q.kind = kind;
            q.reason = "only this";
            const auto done = s.svc->commit(q, Actor::user());
            if (!done.ok()) qWarning("refused: %s %s", done.error().code.c_str(), done.error().message.c_str());
            return done.ok() ? done->revision.str() : std::string();
        };
        mg::orch::IntentConstraint wish;
        wish.id = "calm";
        wish.value = "stay calm";
        const std::string constrained = only(envelopeFromScore(scoreWith(61), {wish}).value(), ChangeKind::Constraints);
        mg::Composition regional = scoreWith(61);
        mg::RegionLock region;
        region.id = "rl1";
        region.end = 1920;
        region.reason = "keep";
        QVERIFY(mg::setRegionLocks(regional, {region}).ok());
        const std::string locked = only(envelopeFromScore(regional, {wish}).value(), ChangeKind::LockChange);
        QVERIFY(!constrained.empty() && !locked.empty());
        const std::vector<std::string> want{s.hash(a), s.hash(constrained), s.hash(locked)};
        const auto r = s.salvage({between});
        SALVAGED(r);
        QVERIFY(adds(r.value()) && r->total == 6 && r->saved == 4 && r->lost == 1);
        QCOMPARE(r->sameAsBefore.size(), std::size_t(1));
        QCOMPARE(r->sameAsBefore[0].sourceId, back->revision.str());
        QCOMPARE(r->sameAsBefore[0].equals, a);
        QCOMPARE(r->sameAsBefore[0].sequence, back->sequence);
        QCOMPARE(Salvaged(s).hashes("main"), want);
    }

    void branchWithoutIntactAncestor() {
        Song s(song("orphan"));
        const std::string one = s.first(), two = s.add(scoreWith(61));
        QVERIFY(s.svc->createBranch("idea", BranchKind::Alternative, two, Actor::user()).ok());
        const std::string three = s.add(scoreWith(62)), idea = s.add(scoreWith(70), ChangeKind::ManualEdit, "idea");
        const std::vector<std::string> wantMain{s.hash(three)}, wantIdea{s.hash(idea)};
        const auto r = s.salvage({one, two});
        SALVAGED(r);
        QVERIFY(adds(r.value()) && r->saved == 2 && r->lost == 2);
        QCOMPARE(r->reforks.size(), std::size_t(1));
        QCOMPARE(r->reforks[0].branch, std::string("idea"));
        QCOMPARE(r->reforks[0].sourceFork, two);
        QVERIFY(r->reforks[0].usedInstead.empty());
        Salvaged made(s);
        QCOMPARE(made.hashes("main"), wantMain);
        QCOMPARE(made.hashes("idea"), wantIdea);
    }

    void mergeKeepsFirstParent() {
        Song s(song("merge"));
        const std::string two = s.add(scoreWith(61));
        QVERIFY(s.svc->createBranch("idea", BranchKind::Alternative, two, Actor::user()).ok());
        const std::string idea = s.add(scoreWith(70), ChangeKind::ManualEdit, "idea");
        ChangeRequest q;
        q.branch = "main";
        q.baseToken = s.svc->snapshot("main")->token.str();
        q.proposed = envelopeFromScore(scoreWith(70)).value();
        q.kind = ChangeKind::Merge;
        q.reason = "merge";
        q.mergeParents = {s.svc->snapshot("idea")->revision.id};
        const auto merged = s.svc->commit(q, Actor::user());
        SALVAGED(merged);
        const std::vector<std::string> want{s.hash(two), s.hash(idea)};
        const auto r = s.salvage({});
        SALVAGED(r);
        QVERIFY(adds(r.value()) && r->saved == 4 && r->lost == 0);
        QCOMPARE(r->droppedMergeParents, (std::vector<std::string>{merged->revision.str()}));
        Salvaged made(s);
        QCOMPARE(made.hashes("main"), want);
        QCOMPARE(made.svc->snapshot("main")->revision.parents.size(), std::size_t(1));
    }

    // A version whose row is gone is named, and the older ones that only it led to are kept: no version is passed over.
    void versionWithoutItsRowIsNamed() {
        for (const bool recordGone : {false, true}) {
            Song s(song(recordGone ? "gone-record" : "gone-row"));
            const std::string two = s.add(scoreWith(61)), three = s.add(scoreWith(62)), four = s.add(scoreWith(63)), five = s.add(scoreWith(64));
            QVERIFY(s.svc->createBranch("idea", BranchKind::Alternative, three, Actor::user()).ok());
            const std::string idea = s.add(scoreWith(80), ChangeKind::ManualEdit, "idea");
            QVERIFY(!five.empty() && !idea.empty());
            const std::vector<std::string> want{s.hash(two), s.hash(four), s.hash(five)};
            const auto when = s.svc->snapshotAt(three)->revision.createdAt;
            const auto r = s.salvage({}, goneRow(three, recordGone));
            SALVAGED(r);
            QVERIFY(adds(r.value()) && r->total == 6 && r->saved == 5 && r->lost == 1);
            QCOMPARE(r->lostVersions[0].sourceId, three);
            QCOMPARE(r->lostVersions[0].sequence, std::uint64_t(3));  // without the record: the only free number below version 4
            QCOMPARE(r->lostVersions[0].code, std::string(kMissingVersionCode));
            QCOMPARE(r->lostVersions[0].branch, std::string(recordGone ? "" : "main"));  // what the song no longer says stays empty
            QCOMPARE(r->lostVersions[0].createdAt.ms, recordGone ? 0 : when.ms);
            QCOMPARE(r->reforks.size(), std::size_t(1));
            QCOMPARE(r->reforks[0].usedInstead, recordGone ? std::string() : two);  // the record names the version before it
            Salvaged made(s);
            QCOMPARE(made.hashes("main"), want);
            auto rd = made.store->read();
            const auto stored = storedSalvageReport(*rd.value());
            SALVAGED(stored);
            QVERIFY(stored->has_value() && *stored.value() == r.value());
        }
    }

    // The newest version of a branch, where only the branch still names it.
    void branchHeadWithoutItsRowIsNamed() {
        Song s(song("gone-head"));
        const std::string two = s.add(scoreWith(61)), three = s.add(scoreWith(62));
        const std::vector<std::string> want{s.hash(two)};
        const auto r = s.salvage({}, goneRow(three, true));
        SALVAGED(r);
        QVERIFY(adds(r.value()) && r->total == 3 && r->saved == 2 && r->lost == 1);
        QCOMPARE(r->lostVersions[0].sourceId, three);
        QCOMPARE(r->lostVersions[0].sequence, std::uint64_t(0));  // its number can't be known
        QCOMPARE(r->lostVersions[0].branch, std::string("main"));  // the branch names it as its newest one
        QVERIFY(r->moreMayBeMissing && !r->partlyRead);            // how many came before it can't be known
        Salvaged made(s);
        QCOMPARE(made.hashes("main"), want);
    }

    // Two neighbours gone with their records: only one is still named, and neither number is certain. Both are counted.
    void unknownStaysUnknown() {
        Song s(song("gone-two"));
        const std::string two = s.add(scoreWith(61)), three = s.add(scoreWith(62)), four = s.add(scoreWith(63));
        QVERIFY(!s.add(scoreWith(64)).empty());
        const auto r = s.salvage({}, goneRow(three, true) + goneRow(four, true));
        SALVAGED(r);
        QVERIFY(adds(r.value()) && r->total == 5 && r->saved == 3 && r->lost == 2);
        std::vector<std::string> named;
        for (const auto& l : r->lostVersions) {
            QCOMPARE(l.sequence, std::uint64_t(0));
            QCOMPARE(l.code, std::string(kMissingVersionCode));
            named.push_back(l.sourceId);
        }
        std::sort(named.begin(), named.end());
        QCOMPARE(named, (std::vector<std::string>{"", four}));
    }

    // Versions that the person removed by a recorded cleanup are not lost ones.
    void removedVersionsAreNotLost() {
        Song s(song("gone-cleaned"));
        const std::string two = s.add(scoreWith(61)), three = s.add(scoreWith(62));
        QVERIFY(!s.add(scoreWith(63)).empty());
        {
            auto rd = s.store->read();
            const std::string id = rd.value()->workspace().value()->id.str();
            rd.value().reset();
            auto tx = s.store->write();
            QVERIFY(tx.ok());
            QVERIFY(tx.value()->appendEvent({processIdGenerator().next<IdKind::Event>().value(), "history.cleanup", id,
                                             "{\"revisions\":[{\"id\":\"" + three + "\",\"sequence\":3}]}", utcNow()}).ok());
            QVERIFY(tx.value()->commit().ok());
        }
        const auto r = s.salvage({}, goneRow(three, false));
        SALVAGED(r);
        QVERIFY(adds(r.value()) && r->total == 3 && r->saved == 3 && r->lost == 0);
    }

    // One damaged row, record or list costs only what it alone would tell: every version that can be read is saved, and the report says so.
    void damagedRecordsCostOnlyThemselves() {
        const QString off = QStringLiteral("PRAGMA foreign_keys=OFF"), any = QStringLiteral("PRAGMA ignore_check_constraints=ON");
        enum Which { EventTime, EventId, EventText, CountedTable, ParentId, SequenceDiffers };
        for (const Which which : {EventTime, EventId, EventText, CountedTable, ParentId, SequenceDiffers}) {
            Song s(song(("one-damage-" + std::to_string(which)).c_str()));
            const std::string two = s.add(scoreWith(61)), three = s.add(scoreWith(62));
            QVERIFY(s.svc->createBranch("idea", BranchKind::Alternative, two, Actor::user()).ok());
            const std::string idea = s.add(scoreWith(70), ChangeKind::ManualEdit, "idea");
            // MG-1641 FR-004: only a damaged fork point moves a branch; here the fork point (two) is intact, so the idea line runs
            // through the copy of two as in the damaged song (compare branchWithoutIntactAncestor, where two is lost and idea starts empty).
            const std::vector<std::string> wantMain{s.hash(two), s.hash(three)}, wantIdea{s.hash(two), s.hash(idea)};
            const QString v = QString::fromStdString(three), record = QStringLiteral("kind = 'revision.committed' AND subject = '%1'").arg(v);
            const QStringList how = which == EventTime      ? QStringList{QStringLiteral("UPDATE events SET created_at = 'not a time of day at' WHERE ") + record}
                                    : which == EventId      ? QStringList{QStringLiteral("UPDATE events SET id = 'evt_damaged' WHERE kind = 'branch.created'")}
                                    : which == EventText    ? QStringList{QStringLiteral("UPDATE events SET payload = '{\"revision\":' WHERE ") + record}
                                    : which == CountedTable ? QStringList{QStringLiteral("DROP TABLE decisions")}
                                    : which == ParentId     ? QStringList{QStringLiteral("UPDATE revision_parents SET parent_id = 'rev_damaged' WHERE revision_id = '%1'").arg(v)}
                                                            : QStringList{QStringLiteral("UPDATE revisions SET sequence = 900000 WHERE id = '%1'").arg(v)};
            const auto r = s.salvage({}, QStringList{off, any} + how);
            SALVAGED(r);
            QVERIFY2(adds(r.value()) && r->total == 4 && r->saved == 4 && r->lost == 0 && !r->moreMayBeMissing, qPrintable(how.last()));
            QCOMPARE(r->partlyRead, which != EventId);  // the id of a record tells nothing about the versions
            Salvaged made(s);
            QCOMPARE(made.hashes("main"), wantMain);  // the order is kept, also where one of two numbers is damaged
            QVERIFY2(made.hashes("idea") == wantIdea, qPrintable(how.last()));
            auto rd = made.store->read();
            const auto stored = storedSalvageReport(*rd.value());
            SALVAGED(stored);
            QVERIFY(stored->has_value() && *stored.value() == r.value());
        }
    }

    // A version whose own row can't be read is lost, with what the row and its record still tell; the others are saved.
    void unreadableRowIsNamed() {
        for (const bool idDamaged : {false, true})
            for (const bool recordGone : {false, true}) {
                Song s(song(("bad-row-" + std::to_string(idDamaged) + std::to_string(recordGone)).c_str()));
                const std::string two = s.add(scoreWith(61)), three = s.add(scoreWith(62)), four = s.add(scoreWith(63));
                const std::vector<std::string> want{s.hash(two), s.hash(four)};
                const auto when = s.svc->snapshotAt(three)->revision.createdAt;
                const QString v = QString::fromStdString(three);
                QStringList how{QStringLiteral("PRAGMA foreign_keys=OFF"), QStringLiteral("PRAGMA ignore_check_constraints=ON"),
                                (idDamaged ? QStringLiteral("UPDATE revisions SET id = 'rev_damaged' WHERE id = '%1'")
                                           : QStringLiteral("UPDATE revisions SET branch_id = 'brn_damaged' WHERE id = '%1'")).arg(v)};
                if (recordGone) how << QStringLiteral("DELETE FROM events WHERE kind = 'revision.committed' AND subject = '%1'").arg(v);
                const auto r = s.salvage({}, how);
                SALVAGED(r);
                QVERIFY(adds(r.value()) && r->total == 4 && r->saved == 3 && r->lost == 1 && !r->moreMayBeMissing);
                QCOMPARE(r->lostVersions[0].sourceId, three);
                QCOMPARE(r->lostVersions[0].sequence, std::uint64_t(3));
                QCOMPARE(r->lostVersions[0].branch, std::string(recordGone ? "" : "main"));
                QCOMPARE(r->lostVersions[0].createdAt.ms, idDamaged && recordGone ? 0 : when.ms);
                QCOMPARE(r->lostVersions[0].code == kMissingVersionCode, idDamaged);
                QCOMPARE(r->partlyRead, idDamaged);
                QCOMPARE(Salvaged(s).hashes("main"), want);
            }
    }

    // The newest versions are gone with their records: every place that still names one is used, and the report says that more may be missing.
    void everyMentionCounts() {
        Song s(song("gone-newest"));
        const std::string two = s.add(scoreWith(61)), named = s.add(scoreWith(62));
        const auto name = s.svc->nameVersion(named, "the good one", Actor::user());
        SALVAGED(name);
        const std::string kept = s.add(scoreWith(63));
        const auto point = s.svc->checkpoint("main", CheckpointReason::Manual, std::nullopt, Actor::user());
        SALVAGED(point);
        const std::string silent = s.add(scoreWith(64)), head = s.add(scoreWith(65));
        const std::vector<std::string> want{s.hash(two)};
        const auto r = s.salvage({}, goneRow(named, true) + goneRow(kept, true) + goneRow(silent, true) + goneRow(head, true));
        SALVAGED(r);
        std::vector<std::string> got, expected{named, kept, head};  // nothing names the version between them
        for (const auto& l : r->lostVersions) {
            got.push_back(l.sourceId);
            QCOMPARE(l.sequence, std::uint64_t(0));
            QCOMPARE(l.code, std::string(kMissingVersionCode));
        }
        std::sort(got.begin(), got.end());
        std::sort(expected.begin(), expected.end());
        QCOMPARE(got, expected);
        QVERIFY(adds(r.value()) && r->total == 5 && r->saved == 2 && r->moreMayBeMissing);
        Salvaged made(s);
        QCOMPARE(made.hashes("main"), want);
        auto rd = made.store->read();
        const auto stored = storedSalvageReport(*rd.value());
        SALVAGED(stored);
        QVERIFY(stored->has_value() && *stored.value() == r.value());
    }

    // A damaged number and a damaged record of a cleanup name no version that never was lost.
    void nothingIsClaimedThatIsNotKnown() {
        {
            Song s(song("big-number"));  // the row's number is damaged and no record tells the true one
            const std::string two = s.add(scoreWith(61)), three = s.add(scoreWith(62));
            const std::vector<std::string> want{s.hash(two), s.hash(three)};
            const QString v = QString::fromStdString(three);
            const auto r = s.salvage({}, {QStringLiteral("UPDATE revisions SET sequence = 900000 WHERE id = '%1'").arg(v),
                                          QStringLiteral("DELETE FROM events WHERE kind = 'revision.committed' AND subject = '%1'").arg(v)});
            SALVAGED(r);
            QVERIFY(adds(r.value()) && r->total == 3 && r->saved == 3 && r->lost == 0 && r->moreMayBeMissing);
            QCOMPARE(Salvaged(s).hashes("main"), want);
        }
        for (const char* damagedPayload : {"{\"revisions\":", "{\"revisions\":[{\"id\":7}]}"}) {
            Song s(song(damagedPayload[13] == '[' ? "cleaned-item" : "cleaned-text"));  // the person removed version 3, and that record is damaged
            const std::string two = s.add(scoreWith(61)), three = s.add(scoreWith(62));
            QVERIFY(!s.add(scoreWith(63)).empty());
            {
                auto rd = s.store->read();
                const std::string id = rd.value()->workspace().value()->id.str();
                rd.value().reset();
                auto tx = s.store->write();
                QVERIFY(tx.ok());
                QVERIFY(tx.value()->appendEvent({processIdGenerator().next<IdKind::Event>().value(), "history.cleanup", id, damagedPayload, utcNow()}).ok());
                QVERIFY(tx.value()->commit().ok());
            }
            // Version 4 is made from version 2 here, as the versions of a cleanup are ones that nothing was made from.
            const auto r = s.salvage({}, goneRow(three, false) + QStringList{QStringLiteral("UPDATE revision_parents SET parent_id = '%1' WHERE parent_id = '%2'")
                                                                                 .arg(QString::fromStdString(two), QString::fromStdString(three))});
            SALVAGED(r);
            QVERIFY2(adds(r.value()) && r->total == 3 && r->saved == 3 && r->lost == 0 && r->partlyRead && r->moreMayBeMissing, damagedPayload);
        }
    }

    // The list is there after a restart, also when it does not fit in one event.
    void reportIsReadBack() {
        Song s(song("many"));
        const std::string two = s.add(scoreWith(61));
        QVERIFY(s.svc->createBranch("idea", BranchKind::Alternative, two, Actor::user()).ok());
        std::vector<std::string> lost{two};
        for (int n = 0; n < 199; ++n) {  // 200 lost versions don't fit in one event of 16 KiB
            mg::Composition c = scoreWith(62);
            c.tracks[0].notes[0].duration = 480 + n;
            lost.push_back(s.add(c));
            QVERIFY(!lost.back().empty());
        }
        QVERIFY(!s.add(scoreWith(99)).empty() && !s.add(scoreWith(70), ChangeKind::ManualEdit, "idea").empty());
        const auto r = s.salvage(lost);
        SALVAGED(r);
        QVERIFY(adds(r.value()) && r->lost == 200 && r->reforks.size() == 1);
        Salvaged made(s);
        auto rd = made.store->read();
        QVERIFY(rd.ok());
        const auto stored = storedSalvageReport(*rd.value());
        SALVAGED(stored);
        QVERIFY(stored->has_value());
        QCOMPARE(stored.value()->lostVersions.size(), std::size_t(200));
        QCOMPARE(stored.value()->lostVersions[7].createdAt.ms, r->lostVersions[7].createdAt.ms);
        QVERIFY(*stored.value() == r.value());
        // A song that was not salvaged has none.
        auto plain = SqliteWorkspaceStore::open(u8(tmp_.filePath(QStringLiteral("song/song.db"))));
        auto plainRead = plain.value()->read();
        const auto none = storedSalvageReport(*plainRead.value());
        QVERIFY(none.ok() && !none->has_value());
    }

    void salvageKeepsIntactAndListsLost() {
        const QByteArray before = sha(damaged_);
        const QString target = tmp_.filePath(QStringLiteral("out/salvaged"));
        QVERIFY(QDir().mkpath(tmp_.filePath(QStringLiteral("out"))));
        auto r = salvageAsNewWorkspace(u8(damaged_), u8(target), "song.db", sqliteStoreOpener());
        QVERIFY2(r.ok(), r.ok() ? "" : (r.error().code + " " + r.error().message).c_str());
        QCOMPARE(sha(damaged_), before);  // the source is never written
        const SalvageReport& rep = r.value();
        qInfo("total %zu saved %zu lost %zu reforks %zu", rep.total, rep.saved, rep.lost, rep.reforks.size());
        QCOMPARE(rep.total, std::size_t(8));
        QCOMPARE(rep.saved, std::size_t(6));
        QCOMPARE(rep.lost, std::size_t(2));
        QVERIFY(rep.sameAsBefore.empty());
        QCOMPARE(rep.lostVersions.size(), std::size_t(2));
        QCOMPARE(rep.lostVersions[0].sourceId, mainIds_[4]);
        QCOMPARE(rep.lostVersions[0].branch, std::string("main"));
        QCOMPARE(rep.lostVersions[1].branch, std::string("alternative"));
        for (const auto& l : rep.lostVersions) QVERIFY(l.code.rfind("ws.", 0) == 0);
        QCOMPARE(rep.reforks.size(), std::size_t(1));
        QCOMPARE(rep.reforks[0].sourceFork, mainIds_[4]);
        QCOMPARE(rep.reforks[0].usedInstead, mainIds_[3]);
        QVERIFY(!rep.fingerprintMismatch);  // a plain file, no backup manifest beside it
        QCOMPARE(rep.notCarried, (std::vector<std::string>{"sessions", "proposals", "named versions", "checkpoints"}));

        auto store = SqliteWorkspaceStore::open(u8(target + QStringLiteral("/song.db")));
        QVERIFY(store.ok());
        auto svc = WorkspaceService::open(*store.value());
        QVERIFY(svc.ok());
        auto history = svc->history("main", 100);
        QVERIFY(history.ok());
        std::vector<std::string> mainScores;
        for (auto it = history->rbegin(); it != history->rend(); ++it) mainScores.push_back(svc->snapshotAt(it->record.id.str())->revision.scoreHash);
        QCOMPARE(mainScores, (std::vector<std::string>{mainScore_[1], mainScore_[2], mainScore_[3], mainScore_[5], mainScore_[6]}));
        auto alt = svc->snapshot("alternative");
        QVERIFY(alt.ok());
        QCOMPARE(alt->revision.scoreHash, altFirstScore_);  // the damaged head is lost; the kept line ends at its first version
        QVERIFY(alt->envelope.score.tracks.size() == 1);
        auto locked = svc->snapshot("main");  // #6 is the head and keeps the lead lock
        QVERIFY(locked.ok() && locked->envelope.score.tracks[0].locked);
        // The event: ids, numbers, codes and branch names only.
        auto rd = store.value()->read();
        QVERIFY(rd.ok());
        auto events = rd.value()->events(1000);
        QVERIFY(events.ok());
        bool seen = false;
        for (const auto& e : events.value())
            if (e.kind == kSalvagedEventKind) {
                seen = true;
                for (const QString& folder : {tmp_.path(), QDir::toNativeSeparators(tmp_.path())})
                    QVERIFY(!QString::fromStdString(e.payload).contains(folder));
            }
        QVERIFY(seen);
    }

    void keptLockStays() {
        const QString target = tmp_.filePath(QStringLiteral("out/locks"));
        auto r = salvageAsNewWorkspace(u8(damaged_), u8(target), "song.db", sqliteStoreOpener());
        QVERIFY(r.ok());
        auto store = SqliteWorkspaceStore::open(u8(target + QStringLiteral("/song.db")));
        QVERIFY(store.ok());
        auto svc = WorkspaceService::open(*store.value());
        QVERIFY(svc.ok());
        auto history = svc->history("main", 100);
        QVERIFY(history.ok() && history->size() == 5);
        // Newest first: #6 (locked lead), then #5 (not locked).
        auto six = svc->snapshotAt(history.value()[0].record.id.str());
        auto five = svc->snapshotAt(history.value()[1].record.id.str());
        QVERIFY(six.ok() && six->envelope.score.tracks[0].locked);
        QVERIFY(five.ok() && !five->envelope.score.tracks[0].locked);
    }

    void salvageRefusals() {
        // An existing target is left as it was.
        const QString existing = tmp_.filePath(QStringLiteral("out/existing"));
        QVERIFY(QDir().mkpath(existing));
        auto ex = salvageAsNewWorkspace(u8(damaged_), u8(existing), "song.db", sqliteStoreOpener());
        QVERIFY(!ex.ok() && ex.error().code == "ws.restore.exists");
        QVERIFY(QDir(existing).isEmpty());
        // A file that is not a song does not open; nothing is made.
        QVERIFY(QDir().mkpath(tmp_.filePath(QStringLiteral("junk"))));  // in a folder of its own: a target may not lie beside the source
        const QString junk = tmp_.filePath(QStringLiteral("junk/junk.db"));
        {
            QFile f(junk);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("not a database at all");
        }
        const QString none = tmp_.filePath(QStringLiteral("out/none"));
        auto bad = salvageAsNewWorkspace(u8(junk), u8(none), "song.db", sqliteStoreOpener());
        QVERIFY2(!bad.ok() && bad.error().code == "ws.salvage.open", bad.ok() ? "opened" : bad.error().code.c_str());
        QVERIFY(!QFileInfo::exists(none));
        // Every version damaged: nothing intact, nothing made.
        const QString all = tmp_.filePath(QStringLiteral("all/song.db"));
        QVERIFY(QDir().mkpath(tmp_.filePath(QStringLiteral("all"))));
        QVERIFY(QFile::copy(tmp_.filePath(QStringLiteral("song/song.db")), all));  // the undamaged song: flip each version once
        std::vector<std::string> hashes;
        {
            QSqlDatabase c = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg1641_list"));
            c.setDatabaseName(all);
            QVERIFY(c.open());
            QSqlQuery q(c);
            QVERIFY(q.exec(QStringLiteral("SELECT envelope_hash FROM revisions")));
            while (q.next()) hashes.push_back(q.value(0).toString().toStdString());
            q.finish();
            c.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("mg1641_list"));
        QVERIFY(damage(all, hashes));
        const QString nothing = tmp_.filePath(QStringLiteral("out/nothing"));
        auto empty = salvageAsNewWorkspace(u8(all), u8(nothing), "song.db", sqliteStoreOpener());
        QVERIFY2(!empty.ok() && empty.error().code == "ws.salvage.nothing", empty.ok() ? "made" : empty.error().code.c_str());
        QVERIFY(!QFileInfo::exists(nothing));
    }
};

MG_QTEST_GUILESS_MAIN(test_salvage_restore, TestSalvageRestore)
#include "test_salvage_restore.moc"
