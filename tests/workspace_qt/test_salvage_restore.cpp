// MG-1641 backlog.cap_0229.ac06_salvage_lists_damaged_versions: salvage restore of a song with two damaged versions (main #4
// and the alternative's second version) makes a new song from the six intact versions, lists the two lost ones with
// their branch and code, forks the alternative again from the copy of #3 (its fork point #4 is lost) and says so, keeps
// the source file unchanged and puts no folder text in the report or the event. Refusals: nothing intact, a source that
// does not open, an existing target; a kept track lock stays. Real SQLite files (QtSql for the damage); nothing is sent.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>
#include <map>
#include <string>
#include <vector>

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

}  // namespace

class TestSalvageRestore : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;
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
        QCOMPARE(rep.saved + rep.lost, rep.total);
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
        // The event: ids and numbers only.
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
        const QString junk = tmp_.filePath(QStringLiteral("junk.db"));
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
