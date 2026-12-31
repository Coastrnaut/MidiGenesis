// MG-4303 FR-012: a copy that is restored from a backup or an archive may be older than a private mark of its song. It is closed to an AI from
// the moment it exists, and opens only after its original was looked at. Real SQLite files and the built midigenesis_ws. Cases:
//   damaged, locked   the original is there but can't be read: the copy stays closed, and the person can open it
//   stopped           a real second process ends between the steps: the copy it leaves is closed
//   not_found         no original beside the source, or another song there: the copy stays closed, the caller is told, and one step of the person opens it
//   history_opened    a song with a damaged history record is closed; settling leaves it closed; the person opens it, and the record stays as it is
//   history_original  a damaged original proves nothing about a copy, also after the person opened it
//   history_restored  a copy of a song that was opened like this isn't open itself
//   history_cut       events that can be read only up to a point count as a damaged record
//   salvaged          a salvaged song is closed until the person opens it, also when its marked version was lost; marks that were kept hold after that
//   no_identity       a restored song without an identity fails and leaves nothing, because nobody would find its closing
//   command           midigenesis_ws restore says each of these on standard error
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>
#include <cstdlib>
#include <string>

#include "../core_standalone/pass_through_reader.h"
#include "../core_standalone/private_canary.h"
#include "../core_standalone/private_closed_copy.h"
#include "../gui/mg5313_records.h"
#include "damaged_history.h"
#include "held_file.h"
#include "midigenesis/ai/private_gate.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/workspace/restore.h"
#include "midigenesis/workspace/salvage_restore.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;
namespace pc = private_canary;

namespace {

constexpr const char* kStopSource = "MG_PRIVATE_COPY_SOURCE";
constexpr const char* kStopTarget = "MG_PRIVATE_COPY_TARGET";
constexpr const char* kStopOriginal = "MG_PRIVATE_COPY_ORIGINAL";  // set: the marks are taken over before the stop

std::string databaseIn(const QString& folder) { return QDir(folder).filePath(QString::fromLatin1(kDatabaseFileName)).toStdString(); }

bool commitSong(WorkspaceService& s, const mg::Composition& c) {
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = s.snapshot("main")->token.str();
    r.proposed = envelopeFromScore(c).value();
    r.reason = "song";
    return s.commit(r, Actor::user()).ok();
}

// A song folder: a backup and an archive from before the mark, then the mark on its third track.
struct Yard {
    QTemporaryDir d;
    QString song = d.filePath("song"), archive = d.filePath("song/early.mgarchive"), backup;
    bool make() {
        if (!QDir().mkpath(song)) return false;
        auto store = SqliteWorkspaceStore::open(databaseIn(song));
        if (!store.ok()) return false;
        auto s = WorkspaceService::create(*store.value(), "Yard");
        if (!s.ok() || !commitSong(s.value(), pc::song())) return false;
        BackupRequest b;
        b.root = QDir(song).filePath("backups").toStdString();
        auto made = createBackup(*store.value(), b, sqliteStoreOpener());
        ArchiveRequest a;
        a.target = archive.toStdString();
        if (!made.ok() || !exportArchive(*store.value(), a, sqliteStoreOpener()).ok()) return false;
        backup = QString::fromStdString(made->directory);
        PrivateMarksChange mark;
        mark.branch = "main";
        mark.add = pc::trackMark(pc::song(), 2, "");
        return s->changePrivateMarks(mark, Actor::user()).ok();
    }
    bool damage() {
        for (const char* beside : {"-wal", "-shm"}) QFile::remove(QString::fromStdString(databaseIn(song)) + beside);
        QFile f(QString::fromStdString(databaseIn(song)));
        return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(QByteArray(8192, 'x')) == 8192;
    }
    bool restore(const QString& name) { return restoreCopyAsNewWorkspace(backup.toStdString(), d.filePath(name).toStdString(), kDatabaseFileName, sqliteStoreOpener()).ok(); }
    mg::Result<OriginalMarks> take(const QString& name, const QString& source) {
        return takeMarksOfOriginal(databaseIn(d.filePath(name)), source.toStdString(), nullptr, sqliteStoreOpener());
    }
};

mg::PrivateMarks marksIn(const QString& folder) {
    auto store = SqliteWorkspaceStore::open(databaseIn(folder));
    if (!store.ok()) qFatal("%s", store.error().message.c_str());
    auto s = WorkspaceService::open(*store.value());
    if (!s.ok()) qFatal("%s", s.error().message.c_str());
    return s->presentPrivateMarks().marks;
}
bool closed(const mg::PrivateMarks& m) {
    const auto no = mg::ai::privateRefusal(m);
    return m.uncheckedCopy && no && no->message.find(pc::kClosedCopyWords) != std::string::npos;
}
// What the sentence tells the person to do: one step. It holds when the song is opened again.
bool openedByThePerson(const QString& folder) {
    {
        auto store = SqliteWorkspaceStore::open(databaseIn(folder));
        if (!store.ok()) return false;
        auto s = WorkspaceService::open(*store.value());
        PrivateMarksChange step;
        step.openCopy = true;
        if (!s.ok() || !s->changePrivateMarks(step, Actor::user()).ok()) return false;
    }
    return !marksIn(folder).any();
}

// A store whose song loses its identity after the first look (WorkspaceService::open), as when the file is damaged in between.
class NamelessReader final : public PassThroughReader {
public:
    mg::Result<std::optional<WorkspaceRecord>> workspace() override { return std::optional<WorkspaceRecord>(); }
};
class NamelessStore final : public WorkspaceStore {
public:
    NamelessStore(std::unique_ptr<WorkspaceStore> store, int* looks) : in_(std::move(store)), looks_(looks) {}
    mg::Result<std::unique_ptr<StoreReader>> read() override {
        auto r = in_->read();
        if (!r.ok() || ++*looks_ == 1) return r;
        auto nameless = std::make_unique<NamelessReader>();
        nameless->in = std::move(r).take();
        return std::unique_ptr<StoreReader>(std::move(nameless));
    }
    mg::Result<std::unique_ptr<StoreTransaction>> write() override { return in_->write(); }
    bool readOnly() const override { return in_->readOnly(); }
    mg::Result<std::vector<std::string>> integrityProblems() override { return in_->integrityProblems(); }

private:
    std::unique_ptr<WorkspaceStore> in_;
    int* looks_;
};

}  // namespace

class TestPrivateCopies : public QObject {
    Q_OBJECT
private slots:
    void damaged() {
        Yard y;
        QVERIFY(y.make() && y.restore("copy") && y.damage());
        QVERIFY(!y.take("copy", y.backup).ok());
        QVERIFY(closed(marksIn(y.d.filePath("copy"))));
        QVERIFY(openedByThePerson(y.d.filePath("copy")));
    }

    void locked() {
        if (!mg::test::kHoldsBlock) QSKIP("an open file stops nobody on this system");
        Yard y;
        QVERIFY(y.make() && y.restore("copy"));
        {
            mg::test::HeldFile held(mg::pathFromUtf8(databaseIn(y.song)), mg::test::Shares::Nothing, std::chrono::minutes(2));
            QVERIFY(held.held());
            const auto taken = y.take("copy", y.backup);
            held.release();
            QVERIFY(!taken.ok());
        }
        QVERIFY(closed(marksIn(y.d.filePath("copy"))));
        // Free again: the marks are taken over, and only they hold.
        const auto taken = y.take("copy", y.backup);
        QVERIFY2(taken.ok() && taken.value() == OriginalMarks::Taken, taken.ok() ? "not found" : taken.error().message.c_str());
        const auto now = marksIn(y.d.filePath("copy"));
        QVERIFY(now.state == mg::PrivateState::Some && mg::trackHasPrivatePart(now, pc::song().tracks[2].id));
    }

    void stopped() {
        if (qEnvironmentVariableIsSet(kStopTarget)) {  // the second process: it ends without any clean-up
            const std::string target = qgetenv(kStopTarget).toStdString();
            if (!restoreCopyAsNewWorkspace(qgetenv(kStopSource).toStdString(), target, kDatabaseFileName, sqliteStoreOpener()).ok()) std::_Exit(3);
            if (qEnvironmentVariableIsSet(kStopOriginal)) {
                auto copy = SqliteWorkspaceStore::open(databaseIn(QString::fromStdString(target)));
                auto original = SqliteWorkspaceStore::open(databaseIn(QString::fromUtf8(qgetenv(kStopOriginal))));
                if (!copy.ok() || !original.ok()) std::_Exit(4);
                auto s = WorkspaceService::open(*copy.value());
                if (!s.ok()) std::_Exit(5);
                const auto taken = s->takePrivateMarksOf(*original.value(), Actor::user());
                std::_Exit(taken.ok() && taken.value() ? 77 : 6);
            }
            std::_Exit(77);
        }
        Yard y;
        QVERIFY(y.make());
        for (const QString& name : {QStringLiteral("early"), QStringLiteral("late")}) {
            QProcess p;
            auto env = QProcessEnvironment::systemEnvironment();
            env.insert(QLatin1String(kStopSource), y.backup);
            env.insert(QLatin1String(kStopTarget), y.d.filePath(name));
            if (name == "late") env.insert(QLatin1String(kStopOriginal), y.song);
            p.setProcessEnvironment(env);
            p.start(QCoreApplication::applicationFilePath(), {"test_private_copies", "stopped"});
            QVERIFY(p.waitForFinished(120000));
            QVERIFY2(p.exitCode() == 77, (QByteArray::number(p.exitCode()) + p.readAll() + p.readAllStandardError()).constData());
            QVERIFY(closed(marksIn(y.d.filePath(name))));
        }
        QVERIFY(openedByThePerson(y.d.filePath("early")));
    }

    void not_found() {
        Yard y;
        QVERIFY(y.make());
        // In a folder of its own, and in the folder of another song that has marks: those aren't this song's.
        QVERIFY(QDir().mkpath(y.d.filePath("downloads/a/b/c")) && QDir().mkpath(y.d.filePath("other")));
        {
            auto store = SqliteWorkspaceStore::open(databaseIn(y.d.filePath("other")));
            QVERIFY(store.ok());
            auto other = WorkspaceService::create(*store.value(), "Other");
            QVERIFY(other.ok() && commitSong(other.value(), pc::withParts()));
        }
        for (const QString& place : {QStringLiteral("downloads/a/b/c"), QStringLiteral("other")}) {
            const QString archive = y.d.filePath(place + "/early.mgarchive"), name = "from-" + place.section('/', 0, 0);
            QVERIFY(QFile::copy(y.archive, archive));
            QVERIFY(importArchiveAsNewWorkspace(archive.toStdString(), y.d.filePath(name).toStdString(), kDatabaseFileName, sqliteStoreOpener()).ok());
            QVERIFY(closed(marksIn(y.d.filePath(name))));
            const auto taken = y.take(name, archive);
            QVERIFY(taken.ok() && taken.value() == OriginalMarks::NotFound);
            QVERIFY(closed(marksIn(y.d.filePath(name))));
            QVERIFY(openedByThePerson(y.d.filePath(name)));
        }
    }

    // Another copy has the same identity, but it isn't the original: its marks are taken, and the new copy stays closed.
    void other_copy() {
        for (const bool byOlderProgram : {false, true}) {
            Yard y;
            QVERIFY(y.make() && QDir().mkpath(y.d.filePath("downloads/a/b/c")));
            const QString away = y.d.filePath("downloads/a/b/c/early.mgarchive");
            QVERIFY(QFile::copy(y.archive, away));
            const auto import = [&](const QString& name) {
                return importArchiveAsNewWorkspace(away.toStdString(), y.d.filePath(name).toStdString(), kDatabaseFileName, sqliteStoreOpener()).ok();
            };
            QVERIFY(import("first") && openedByThePerson(y.d.filePath("first")));
            auto first = SqliteWorkspaceStore::open(databaseIn(y.d.filePath("first")));
            QVERIFY(first.ok());
            if (byOlderProgram) QVERIFY(pc::closeAsRestoredCopy(*first.value(), R"({"actor":"system"})"));
            const auto taken = [&](const QString& name, WorkspaceStore* open) {
                return takeMarksOfOriginal(databaseIn(y.d.filePath(name)), away.toStdString(), open, sqliteStoreOpener());
            };
            QVERIFY(import("second"));
            const auto second = taken("second", first.value().get());  // the opened copy is the open song
            QVERIFY(second.ok() && second.value() == OriginalMarks::NotFound && closed(marksIn(y.d.filePath("second"))));
            {  // a mark on the other copy is taken over, and the new copy still stays closed
                auto s = WorkspaceService::open(*first.value());
                PrivateMarksChange mark;
                mark.branch = "main";
                mark.add = pc::trackMark(pc::song(), 2, "");
                QVERIFY(s.ok() && s->changePrivateMarks(mark, Actor::user()).ok());
            }
            QVERIFY(import("third"));
            const auto third = taken("third", first.value().get());
            QVERIFY(third.ok() && third.value() == OriginalMarks::NotFound && closed(marksIn(y.d.filePath("third"))));
            QVERIFY(!openedByThePerson(y.d.filePath("third")));
            QVERIFY(mg::trackHasPrivatePart(marksIn(y.d.filePath("third")), pc::song().tracks[2].id) && !marksIn(y.d.filePath("third")).uncheckedCopy);
        }
    }

    void history_opened() {
        Yard y;
        QVERIFY(y.make() && y.restore("copy") && openedByThePerson(y.d.filePath("copy")));  // a song without marks
        const QString folder = y.d.filePath("copy");
        QVERIFY(pc::damageHistory(databaseIn(folder)));
        const QString record = pc::damagedRecord(databaseIn(folder));
        QVERIFY(!record.isEmpty());
        const auto named = [&](const mg::PrivateMarks& m) {
            const auto no = mg::ai::privateRefusal(m);
            return m.damagedHistory && !m.uncheckedCopy && no && no->message.find(pc::kDamagedWords) != std::string::npos && no->message.find("Open to AI") != std::string::npos;
        };
        QVERIFY(named(marksIn(folder)));
        std::string mark;
        {
            auto store = SqliteWorkspaceStore::open(databaseIn(folder));
            QVERIFY(store.ok());
            auto s = WorkspaceService::open(*store.value());
            QVERIFY(s.ok());
            PrivateMarksChange step;
            step.openCopy = true;
            for (const auto& other : {Actor::agent("bassist"), Actor::cli(false, CliDriver::Script), Actor::cli(false, CliDriver::AgentSession)})
                QVERIFY(!s->changePrivateMarks(step, other).ok());
            step = {};
            step.settle = true;
            const auto settled = s->changePrivateMarks(step, Actor::user());
            QVERIFY2(settled.ok(), settled.ok() ? "" : settled.error().message.c_str());
            mark = settled->mark;
            QVERIFY(named(settled->present) && settled->present.marks.size() == 1);  // still closed, and the caller sees it
        }
        QVERIFY(named(marksIn(folder)));
        QVERIFY(!openedByThePerson(folder));  // opened, but the mark on the whole song stays
        QCOMPARE(int(marksIn(folder).state), int(mg::PrivateState::Whole));
        {
            auto store = SqliteWorkspaceStore::open(databaseIn(folder));
            auto s = WorkspaceService::open(*store.value());
            PrivateMarksChange step;
            step.remove = {mark};
            QVERIFY(s.ok() && s->changePrivateMarks(step, Actor::user()).ok());
            step = {};
            step.openCopy = true;
            QVERIFY(!s->changePrivateMarks(step, Actor::user()).ok());  // nothing left to open
        }
        QVERIFY(!marksIn(folder).any());
        QCOMPARE(pc::damagedRecord(databaseIn(folder)), record);
    }

    void history_original() {
        for (const bool marked : {true, false}) {
            Yard y;
            QVERIFY(y.make() && y.restore("before") && y.restore("after"));
            if (!marked) {
                auto store = SqliteWorkspaceStore::open(databaseIn(y.song));
                auto s = WorkspaceService::open(*store.value());
                PrivateMarksChange step;
                step.remove = {s->presentPrivateMarks().marks.marks.at(0).id};
                QVERIFY(s->changePrivateMarks(step, Actor::user()).ok());
            }
            QVERIFY(pc::damageHistory(databaseIn(y.song)));
            QVERIFY(!y.take("before", y.backup).ok() && closed(marksIn(y.d.filePath("before"))));
            QCOMPARE(openedByThePerson(y.song), !marked);
            QVERIFY(!marksIn(y.song).damagedHistory);
            QVERIFY(!y.take("after", y.backup).ok());
            const auto copy = marksIn(y.d.filePath("after"));
            QVERIFY(closed(copy));
            // What the opened original knows is taken over all the same, so it still holds when the person opens the copy.
            QCOMPARE(copy.marks.size(), std::size_t(marked ? 1 : 0));
        }
    }

    void history_restored() {
        Yard y;
        QVERIFY(y.make());
        {
            auto store = SqliteWorkspaceStore::open(databaseIn(y.song));
            auto s = WorkspaceService::open(*store.value());
            QVERIFY(s.ok() && s->setViewPreference(kDamagedOpenScope, kDamagedOpenKey, "2026-12-31T00:00:00.000Z").ok());
            BackupRequest b;
            b.root = QDir(y.song).filePath("backups").toStdString();
            auto made = createBackup(*store.value(), b, sqliteStoreOpener());
            QVERIFY(made.ok());
            y.backup = QString::fromStdString(made->directory);
        }
        QVERIFY(y.restore("copy") && pc::damageHistory(databaseIn(y.d.filePath("copy"))));
        QVERIFY(marksIn(y.d.filePath("copy")).damagedHistory);
    }

    // The song's events can be read only up to a point before the closing: as with a damaged record, and it proves nothing as an original either.
    void history_cut() {
        Yard y;
        QVERIFY(y.make() && y.restore("copy") && y.restore("other"));
        const QString folder = y.d.filePath("copy");
        QVERIFY(closed(marksIn(folder)));
        QString closing;
        mg5313::setApart(folder, QString::fromLatin1(kWorkspaceRestoredEvent), &closing, 40, "judge.pair.result");
        if (QTest::currentTestFailed()) return;
        auto store = SqliteWorkspaceStore::open(databaseIn(folder));  // before the damage: a song that is damaged then is opened read-only
        QVERIFY(store.ok());
        auto s = WorkspaceService::open(*store.value());
        QVERIFY(s.ok() && closed(s->presentPrivateMarks().marks));
        mg5313::Broken list(folder, closing);
        QVERIFY(list.works());
        const auto now = s->presentPrivateMarks().marks;
        const auto no = mg::ai::privateRefusal(now);
        QVERIFY(now.damagedHistory && no && no->message.find(pc::kDamagedWords) != std::string::npos);
        auto other = SqliteWorkspaceStore::open(databaseIn(y.d.filePath("other")));
        QVERIFY(other.ok());
        auto o = WorkspaceService::open(*other.value());
        QVERIFY(o.ok() && !o->takePrivateMarksOf(*store.value(), Actor::user()).ok());
        QVERIFY(list.putBack() && closed(s->presentPrivateMarks().marks));
    }

    // `workspace.salvaged` isn't in knownSongEvent on purpose: what was lost may have been marked.
    void salvaged() {
        for (const bool lost : {true, false}) {
            Yard y;
            QVERIFY(y.make());
            if (lost) {  // the only marked version is the newest one
                bool ok = false;
                pc::onSongFile(databaseIn(y.song), QStringLiteral("UPDATE blobs SET data = zeroblob(size) WHERE hash = (SELECT envelope_hash FROM revisions ORDER BY sequence DESC LIMIT 1)"), &ok);
                QVERIFY(ok);
            }
            const QString folder = y.d.filePath("salvaged");
            const auto report = salvageAsNewWorkspace(databaseIn(y.song), folder.toStdString(), kDatabaseFileName, sqliteStoreOpener());
            QVERIFY2(report.ok(), report.ok() ? "" : report.error().message.c_str());
            QCOMPARE(report->lost, std::size_t(lost ? 1 : 0));
            const auto now = marksIn(folder);
            const auto no = mg::ai::privateRefusal(now);
            QVERIFY(now.damagedHistory && no && no->message.find(pc::kDamagedWords) != std::string::npos && no->message.find("Open to AI") != std::string::npos);
            QCOMPARE(now.marks.size(), std::size_t(lost ? 0 : 1));
            QCOMPARE(openedByThePerson(folder), lost);
            const auto after = marksIn(folder);  // opened again: the step holds, and so does a mark that was kept
            QVERIFY(!after.damagedHistory && mg::trackHasPrivatePart(after, pc::song().tracks[2].id) == !lost);
        }
    }

    void no_identity() {
        Yard y;
        QVERIFY(y.make());
        int looks = 0;
        const StoreOpener open = [&looks](const std::string& path, bool readOnly) -> mg::Result<std::unique_ptr<WorkspaceStore>> {
            auto store = sqliteStoreOpener()(path, readOnly);
            if (!store.ok() || path.find(".restoring-") == std::string::npos) return store;
            return std::unique_ptr<WorkspaceStore>(std::make_unique<NamelessStore>(std::move(store).take(), &looks));
        };
        const auto made = restoreCopyAsNewWorkspace(y.backup.toStdString(), y.d.filePath("copy").toStdString(), kDatabaseFileName, open);
        QVERIFY(looks >= 2);  // the song had its identity when it was opened, and none afterwards
        QVERIFY(!made.ok());
        QCOMPARE(made.error().code, std::string("ws.backup.integrity"));
        QCOMPARE(QDir(y.d.path()).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot), QStringList{"song"});
    }

    void command() {
        for (const char* session : {"MIDIGENESIS_AGENT_SESSION", "CLAUDECODE", "CODEX_SANDBOX"}) qputenv(session, "0");  // the person's own terminal
        Yard y;
        QVERIFY(y.make() && QDir().mkpath(y.d.filePath("downloads/a/b/c")));
        const auto restore = [&](const QString& source, const QString& name) {
            QProcess p;
            p.start(QStringLiteral(MG_WS_EXE), {"restore", source, "--into", y.d.filePath(name)});
            if (!p.waitForFinished(120000) || p.exitStatus() != QProcess::NormalExit || p.exitCode() != 0)
                return "failed: " + QByteArray::number(p.exitCode()) + p.readAllStandardError();
            return p.readAllStandardError();
        };
        for (const auto& [source, name] : {std::pair{y.backup, QStringLiteral("by-backup")}, std::pair{y.archive, QStringLiteral("by-archive")}}) {
            const QByteArray said = restore(source, name);
            QVERIFY2(!said.startsWith("failed") && !said.contains(kOriginalNotFound) && !said.contains(kMarksNotTaken), said.constData());
            QVERIFY(mg::trackHasPrivatePart(marksIn(y.d.filePath(name)), pc::song().tracks[2].id) && !marksIn(y.d.filePath(name)).uncheckedCopy);
        }
        const QString away = y.d.filePath("downloads/a/b/c/early.mgarchive");
        QVERIFY(QFile::copy(y.archive, away));
        const QByteArray alone = restore(away, "alone");
        QVERIFY2(!alone.startsWith("failed") && alone.contains(kOriginalNotFound) && alone.contains(kOpenCopyInWindow) && !alone.contains("--open-to-ai"), alone.constData());
        QVERIFY(closed(marksIn(y.d.filePath("alone"))));
        {  // a program without a terminal can't open it, whatever it is called
            QProcess p;
            p.start(QStringLiteral(MG_WS_EXE), {"studio", "private", "settle", "--open-to-ai", "--project", y.d.filePath("alone")});
            QVERIFY(p.waitForFinished(120000));
            QVERIFY2(p.exitStatus() == QProcess::NormalExit && p.exitCode() == 7, (p.readAll() + p.readAllStandardError()).constData());
            QVERIFY(closed(marksIn(y.d.filePath("alone"))) && openedByThePerson(y.d.filePath("alone")));
        }
        QVERIFY(y.damage());
        const QByteArray unread = restore(y.backup, "unread");
        QVERIFY2(!unread.startsWith("failed") && unread.contains(kMarksNotTaken) && unread.contains(kOpenCopyInWindow), unread.constData());
        QVERIFY(closed(marksIn(y.d.filePath("unread"))));
    }
};

MG_QTEST_GUILESS_MAIN(test_private_copies, TestPrivateCopies)
#include "test_private_copies.moc"
