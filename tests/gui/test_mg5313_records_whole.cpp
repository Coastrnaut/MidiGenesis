// MG-5313: nothing that costs money is sent while the song's records can be read only in part. Made-up songs in temporary folders and a
// MOCK that counts as a model that costs money: no network, no key, no real model. A second studio process starts a run and is ended by
// force; this test opens the song, damages one page of its list of entries behind the first rows, and does what the person does then.
// Everything here builds with the program before the feature too, so one run there shows which tests are red.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QSaveFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <chrono>
#include <functional>
#include <memory>
#include <thread>

#include "composer_session.h"
#include "document.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/durable_role_loops.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {

const char* kPlan =
    "MGL 1\nCOMPOSITION \"Records fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";
const QString kCode = QStringLiteral("ws.store.part_read");
const QString kResumeKey = QStringLiteral("composer.resume");
const QString kDispatched = QStringLiteral("toolloop.turn_dispatched");

QString database(const QString& song) { return QDir(song).filePath(QString::fromUtf8(ws::kDatabaseFileName)); }

// The song file as another program sees it. The first column of the first row, if there is one. `rows`: how many could be read.
QVariant sql(const QString& song, const QString& statement, bool* worked = nullptr, int* rows = nullptr) {
    QVariant first;
    bool ok = false;
    {
        auto db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg5313"));
        db.setDatabaseName(database(song));
        db.setConnectOptions(QStringLiteral("QSQLITE_BUSY_TIMEOUT=10000"));
        if (db.open()) {
            QSqlQuery q(db);
            (void)q.exec(QStringLiteral("PRAGMA secure_delete = ON"));  // a row that moves leaves nothing on its old page
            q.setForwardOnly(true);
            ok = q.exec(statement);
            int n = 0;
            while (ok && (rows || n == 0) && q.next())
                if (n++ == 0) first = q.value(0);
            if (rows) *rows = n;
            if (!ok) qWarning() << statement << q.lastError().text();
        }
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg5313"));
    if (worked) *worked = ok;
    return first;
}

// `n` entries about `subject` that no part of the program reads.
void addNotes(const QString& song, const std::string& subject, int n) {
    auto store = ws::SqliteWorkspaceStore::open(database(song).toStdString(), ws::SqliteOptions{});
    QVERIFY(store.ok());
    auto tx = store.value()->write();
    QVERIFY2(tx.ok(), tx.ok() ? "" : tx.error().message.c_str());
    for (int i = 0; i < n; ++i) {
        auto id = ws::processIdGenerator().next<ws::IdKind::Event>();
        QVERIFY(id.ok());
        QVERIFY(tx.value()->appendEvent(ws::EventRecord{id.value(), "test.note", subject, "{\"text\":\"" + std::string(300, 'x') + "\"}", ws::UtcTime{1'766'826'000'000 + i}}).ok());
    }
    QVERIFY(tx.value()->commit().ok());
}

// The newest entry of `kind`, moved with all later ones behind 40 notes about the same subject, so that a page of its own holds it and the
// list can be read up to there. Its id.
void setApart(const QString& song, const QString& kind, QString* id) {
    const QString newest = QStringLiteral(" FROM events WHERE kind = '%1' ORDER BY seq DESC LIMIT 1").arg(kind);
    *id = sql(song, "SELECT id" + newest).toString();
    QVERIFY(!id->isEmpty());
    const auto subject = sql(song, "SELECT subject" + newest).toString().toStdString();
    const qint64 from = sql(song, "SELECT seq" + newest).toLongLong(), last = sql(song, QStringLiteral("SELECT max(seq) FROM events")).toLongLong();
    addNotes(song, subject, 40);
    if (QTest::currentTestFailed()) return;
    bool ok = false;
    sql(song, QStringLiteral("UPDATE events SET seq = seq + 100000 WHERE seq BETWEEN %1 AND %2").arg(from).arg(last), &ok);
    QVERIFY(ok);
    addNotes(song, subject, 40);
}

// While it lives, the page with the entry `id` can't be read; the rows before it can. The song may be open meanwhile.
class Broken {
public:
    Broken(QString song, const QString& id) : song_(std::move(song)) { damage(id); }
    ~Broken() {
        if (at_ >= 0) (void)write(kept_);
    }
    bool works() const { return at_ >= 0 && read_ > 0 && read_ < all_; }  // the list really breaks off after its first rows
    bool putBack() {
        const bool ok = at_ >= 0 && write(kept_);
        at_ = -1;
        return ok;
    }

private:
    void damage(const QString& id) {
        if (sql(song_, QStringLiteral("PRAGMA wal_checkpoint(TRUNCATE)")) != QVariant(0)) return;  // from here on the pages are in the file itself
        const QString list = QStringLiteral("SELECT id, payload FROM events WHERE subject = '%1' ORDER BY seq")
                                 .arg(sql(song_, QStringLiteral("SELECT subject FROM events WHERE id = '%1'").arg(id)).toString());
        sql(song_, list, nullptr, &all_);
        const int size = sql(song_, QStringLiteral("PRAGMA page_size")).toInt();
        QFile f(database(song_));
        if (size <= 0 || !f.open(QIODevice::ReadOnly)) return;
        for (qint64 at = size; f.seek(at); at += size) {
            const QByteArray page = f.read(size);
            if (page.size() != size) return;
            if (page[0] != 13 || !page.contains(id.toLatin1())) continue;  // 13: a page with rows of a table
            f.close();
            kept_ = page;
            at_ = at;
            if (!write(QByteArray(size, '\xff'))) at_ = -1;
            sql(song_, list, nullptr, &read_);
            return;
        }
    }
    // A change by another program makes an open song look at the file again.
    bool write(const QByteArray& page) {
        QFile f(database(song_));
        if (!f.open(QIODevice::ReadWrite) || !f.seek(at_) || f.write(page) != page.size()) return false;
        f.close();
        bool ok = false;
        sql(song_, QStringLiteral("UPDATE workspace SET title = title"), &ok);
        return ok;
    }
    QString song_;
    qint64 at_ = -1;
    int all_ = 0, read_ = 0;
    QByteArray kept_;
};

// What a refused start may not change: requests, plan attempts, sessions, places for answers and the run's record. An index counts them,
// so this can be read in a damaged song too.
QStringList kept(const QString& song) {
    QStringList out;
    for (const char* what : {"events WHERE kind >= 'toolloop.' AND kind < 'toolloop/'", "events WHERE kind >= 'plan.llm.' AND kind < 'plan.llm/'", "sessions", "tasks", "attempts",
                             "provider_attempts", "candidates", "revisions"})
        out << QLatin1String(what) + ": " + sql(song, QStringLiteral("SELECT count(*) FROM ") + QLatin1String(what)).toString();
    return out;
}

// MOCK: answers every request except number `holdAt`, which it holds until the process is ended. Not `paid`: a model that is free.
class Mock final : public ai::ModelProvider {
public:
    explicit Mock(bool paid = true, int holdAt = -1) : holdAt(holdAt), paid_(paid) {}
    const int holdAt;
    std::atomic<int> requests{0};
    std::atomic<bool> held{false};
    std::function<void(int)> onSend;  // while request n is on its way
    std::string name() const override { return "mock-paid"; }
    bool isMock() const override { return !paid_; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::localCompatibleCapabilities(paid_);
        c.requiresConsent = false;
        return c;
    }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        const int n = ++requests;
        if (onSend) onSend(n);
        if (n == holdAt) {
            held = true;
            std::this_thread::sleep_for(std::chrono::minutes(4));
        }
        ai::StructuredResponse r;
        r.ok = true;
        r.isMock = !paid_;
        r.providerName = name();
        r.usage = {10, 5, 0, 0, true};
        r.text = R"({"commentary":"Checked the song."})";
        r.stopReason = ai::StopReason::EndTurn;
        return r;
    }

private:
    bool paid_;
};

ComposerSessionService::StartParams aiRun() {
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.useTools = false;
    p.providerCalls = 32;
    p.roles = orch::aiSongSessionRoles();
    return p;
}

// The song and its Session tab, as the person finds them after opening the song.
struct Studio {
    using Choice = ComposerSessionService::LoopChoice;
    StudioDocument doc;
    std::unique_ptr<ComposerSessionService> svc;
    int asked = 0;  // questions about a request without an answer
    Choice choice = Choice::Cancel;
    void open(const QString& song) {
        QVERIFY(doc.attachWorkspace(song).ok());
        QVERIFY(!doc.workspaceReadOnly());
        svc = std::make_unique<ComposerSessionService>(&doc);
        svc->setReplacePrompter([](int) { return true; });
        svc->setLoopDecisionPrompter([this](const auto&) {
            ++asked;
            return choice;
        });
        svc->restoreFromWorkspace();
    }
    void ended() { QTRY_VERIFY_WITH_TIMEOUT(!svc->isRunning(), 120000); }
    QString record() { return doc.draft(kResumeKey).value_or(QString()); }
};

QString notStarted(const QString& song) {
    return QStringLiteral("Not started: the records of an earlier AI run in this song can't be read (%1), and that run may have sent requests that were charged. "
                          "The file is %2. Nothing was sent by this start. You can still start offline.").arg(kCode, QDir::toNativeSeparators(database(song)));
}

// Breaks lists of entries off from the thread of a request that is on its way.
struct WhileSending {
    QString song;
    std::vector<std::unique_ptr<Broken>> broken;
    bool ok = true;
    // One list for each subject that the query names.
    void breakLists(const QString& subjects) {
        const QStringList all = sql(song, "SELECT group_concat(id) FROM (" + subjects + ")").toString().split(',', Qt::SkipEmptyParts);
        ok = ok && !all.isEmpty();
        QStringList ids;
        for (const QString& subject : all) {
            addNotes(song, subject.toStdString(), 40);
            ids << sql(song, QStringLiteral("SELECT id FROM events WHERE subject = '%1' ORDER BY seq DESC LIMIT 1 OFFSET 20").arg(subject)).toString();
        }
        addNotes(song, all.value(0).toStdString(), 20);
        for (const QString& id : ids) {
            broken.push_back(std::make_unique<Broken>(song, id));
            ok = ok && broken.back()->works();
        }
    }
};

}  // namespace

class TestMg5313RecordsWhole : public QObject {
    Q_OBJECT
private:
    // A studio starts a run and is ended by force while request `inRequest` is on its way.
    void runAndKill(const QString& song, int inRequest) {
        const QString ready = song + QStringLiteral(".ready");
        QProcess child;
        auto env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("MG_5313_SONG"), song);
        env.insert(QStringLiteral("MG_5313_HOLD"), QString::number(inRequest));
        child.setProcessEnvironment(env);
        child.setProcessChannelMode(QProcess::ForwardedChannels);
        child.start(QCoreApplication::applicationFilePath(), {QStringLiteral("test_mg5313_records_whole"), QStringLiteral("childRunsThenWaits")});
        QVERIFY2(child.waitForStarted(30000), qPrintable(child.errorString()));
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(ready) || child.state() == QProcess::NotRunning, 180000);
        QVERIFY2(QFile::exists(ready), "the child studio ended before it reached the point");
        child.kill();  // no save, no close, no destructor
        QVERIFY(child.waitForFinished(30000));
    }

private slots:
    void childRunsThenWaits() {
        const QString song = qEnvironmentVariable("MG_5313_SONG");
        if (song.isEmpty()) QSKIP("started only by runAndKill");
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(song).ok());
        ComposerSessionService svc(&doc);
        svc.setReplacePrompter([](int) { return true; });
        auto model = std::make_shared<Mock>(true, qEnvironmentVariableIntValue("MG_5313_HOLD"));
        QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), aiRun(), model), qPrintable(svc.statusText()));
        QTRY_VERIFY_WITH_TIMEOUT(model->held.load(), 120000);
        QSaveFile f(song + QStringLiteral(".ready"));
        QVERIFY(f.open(QIODevice::WriteOnly) && f.commit());
        std::this_thread::sleep_for(std::chrono::minutes(3));
        QFAIL("the child studio was not killed");
    }

    // The story of the feature: a request left and its answer never came; the entry about it can't be read. Resume sends nothing, and with
    // the page put back it asks about that request first (FR-002, FR-005, FR-006).
    void resumeSendsNothing() {
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace");
        QString sent;
        runAndKill(song, 1);
        if (!QTest::currentTestFailed()) setApart(song, kDispatched, &sent);
        Studio s;
        if (!QTest::currentTestFailed()) s.open(song);
        if (QTest::currentTestFailed()) return;
        QCOMPARE(s.svc->resumeInfo().decisions.size(), std::size_t(1));  // as long as it can be read
        const QString record = s.record();
        Broken list(song, sent);
        QVERIFY(list.works());
        const QStringList before = kept(song);
        auto model = std::make_shared<Mock>();
        const bool resumed = s.svc->resumeRun(model);
        s.ended();
        QCOMPARE(model->requests.load(), 0);
        QVERIFY(!resumed);
        QCOMPARE(s.svc->statusText(), QStringLiteral("Nothing to resume: the run's records cannot be read (%1).").arg(kCode));
        QCOMPARE(s.asked, 0);
        QCOMPARE(kept(song), before);
        QCOMPARE(s.record(), record);

        QVERIFY(list.putBack());
        QVERIFY(!s.svc->resumeRun(model));
        QCOMPARE(s.asked, 1);
        QCOMPARE(model->requests.load(), 0);
        QCOMPARE(kept(song), before);
    }

    // Readable again: the answered request is not repeated, the open one is asked about once (FR-006).
    void readableAgainGoesOn() {
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace");
        QString sent;
        runAndKill(song, 2);
        if (!QTest::currentTestFailed()) setApart(song, kDispatched, &sent);
        Studio s;
        if (!QTest::currentTestFailed()) s.open(song);
        if (QTest::currentTestFailed()) return;
        auto model = std::make_shared<Mock>();
        {
            Broken list(song, sent);
            QVERIFY(list.works());
            QVERIFY(!s.svc->resumeRun(model));
            QCOMPARE(model->requests.load(), 0);
            QVERIFY(list.putBack());
        }
        s.choice = Studio::Choice::Retry;
        QVERIFY2(s.svc->resumeRun(model), qPrintable(s.svc->statusText()));
        s.ended();
        QCOMPARE(s.asked, 1);
        const int asks = sql(song, QStringLiteral("SELECT count(DISTINCT json_extract(payload, '$.loop')) FROM events WHERE kind = '%1'").arg(kDispatched)).toInt();
        QVERIFY(asks > 1);
        QCOMPARE(model->requests.load(), asks - 1);  // every request of the run except the one that was answered before
    }

    // The window stays open with the refused run: nothing is tried by itself (FR-007).
    void nothingIsTriedByItself() {
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace");
        QString sent;
        runAndKill(song, 1);
        if (!QTest::currentTestFailed()) setApart(song, kDispatched, &sent);
        Studio s;
        if (!QTest::currentTestFailed()) s.open(song);
        if (QTest::currentTestFailed()) return;
        auto model = std::make_shared<Mock>();
        s.svc->setProviderSupplier([model] { return ComposerSessionService::ProviderAccess{model, {}, {}}; });
        Broken list(song, sent);
        QVERIFY(list.works());
        (void)s.svc->resumeRun(model);
        QTest::qWait(3000);
        QCOMPARE(model->requests.load(), 0);
        QVERIFY(list.putBack());
        QTest::qWait(3000);
        QCOMPARE(model->requests.load(), 0);
    }

    // A new run would pay a second time for what the unread request asked (FR-002).
    void newRunSendsNothing() {
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace");
        QString sent;
        runAndKill(song, 1);
        if (!QTest::currentTestFailed()) setApart(song, kDispatched, &sent);
        Studio s;
        if (!QTest::currentTestFailed()) s.open(song);
        if (QTest::currentTestFailed()) return;
        const QString record = s.record();
        Broken list(song, sent);
        QVERIFY(list.works());
        const QStringList before = kept(song);
        auto model = std::make_shared<Mock>();
        const bool started = s.svc->startFromPlanText(QString::fromUtf8(kPlan), aiRun(), model);
        s.ended();
        QCOMPARE(model->requests.load(), 0);
        QVERIFY(!started);
        QCOMPARE(s.svc->statusText(), notStarted(song));
        QCOMPARE(kept(song), before);
        QCOMPARE(s.record(), record);
    }

    // A list breaks off while the run's first request is on its way: its answer is kept, no second request leaves, and the run says why.
    void runningRunSendsNothing_data() {
        QTest::addColumn<QString>("subjects");
        QTest::newRow("the run's status") << "SELECT id FROM sessions";
        QTest::newRow("the next roles' own records") << "SELECT id FROM tasks WHERE id NOT IN (SELECT subject FROM events WHERE kind = 'toolloop.turn_dispatched')";
    }
    void runningRunSendsNothing() {
        QFETCH(QString, subjects);
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace");
        Studio s;
        s.open(song);
        if (QTest::currentTestFailed()) return;
        WhileSending lists{song, {}};
        auto model = std::make_shared<Mock>();
        model->onSend = [&](int n) {
            if (n == 1) lists.breakLists(subjects);
        };
        QVERIFY2(s.svc->startFromPlanText(QString::fromUtf8(kPlan), aiRun(), model), qPrintable(s.svc->statusText()));
        s.ended();
        QVERIFY(lists.ok);
        QCOMPARE(model->requests.load(), 1);
        const QString said = s.svc->statusText();
        QVERIFY2(said.startsWith(QStringLiteral("The saved session of this run could not be read (%1), so nothing more was sent. ").arg(kCode)), qPrintable(said));
        QCOMPARE(said.count(kCode), 1);
        for (const auto& list : lists.broken) QVERIFY(list->putBack());
        QVERIFY2(s.svc->resumeInfo().available, qPrintable(s.svc->resumeInfo().reason));  // the run is kept
        QCOMPARE(sql(song, QStringLiteral("SELECT count(*) FROM events WHERE kind = 'toolloop.turn_answered'")).toInt(), 1);
    }

    // The role's own list breaks off while its request is on its way. The answer that arrived is used; the next role sends nothing (FR-013).
    void arrivedAnswerIsUsed() {
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace");
        Studio s;
        s.open(song);
        if (QTest::currentTestFailed()) return;
        WhileSending lists{song, {}};
        auto model = std::make_shared<Mock>();
        model->onSend = [&](int n) {
            if (n == 1) lists.breakLists(QStringLiteral("SELECT id FROM tasks"));
        };
        QVERIFY2(s.svc->startFromPlanText(QString::fromUtf8(kPlan), aiRun(), model), qPrintable(s.svc->statusText()));
        s.ended();
        QVERIFY(lists.ok);
        QCOMPARE(sql(song, QStringLiteral("SELECT count(*) FROM events WHERE kind = 'toolloop.turn_answered'")).toInt(), 1);
        const auto& roles = s.svc->coordinator()->roleOutcomes();
        QVERIFY(std::any_of(roles.begin(), roles.end(), [](const auto& r) { return r.source != "offline" && !r.fallback; }));
        QCOMPARE(model->requests.load(), 1);
    }

    // A model that doesn't charge has no place in the song. When nobody can tell whether a role has one, nothing is sent and no second
    // place is made (FR-002).
    void freeModelSendsNothing_data() {
        QTest::addColumn<QString>("subjects");
        QTest::addColumn<bool>("atTheStart");
        QTest::newRow("the roles' own records") << "SELECT id FROM tasks" << false;
        QTest::newRow("an earlier run, at the start") << "SELECT id FROM tasks" << true;
    }
    void freeModelSendsNothing() {
        QFETCH(QString, subjects);
        QFETCH(bool, atTheStart);
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace");
        {  // an earlier run that came to its end
            Studio first;
            first.open(song);
            if (QTest::currentTestFailed()) return;
            QVERIFY2(first.svc->startFromPlanText(QString::fromUtf8(kPlan), aiRun(), std::make_shared<Mock>()), qPrintable(first.svc->statusText()));
            first.ended();
            if (QTest::currentTestFailed()) return;
        }
        Studio s;
        s.open(song);
        if (QTest::currentTestFailed()) return;
        {
            auto* folder = s.doc.workspaceService();
            const auto session = orch::answerSession(folder->store(), s.doc.activeBranchId().toStdString(), orch::aiSongSessionRoles());
            QVERIFY(session.ok());
            s.svc->setDurableLoopSession(session.value());
        }
        WhileSending lists{song, {}};
        auto model = std::make_shared<Mock>(false);
        if (atTheStart) lists.breakLists(subjects);
        else
            model->onSend = [&](int n) {
                if (n == 1) lists.breakLists(subjects);
            };
        const QStringList before = kept(song);
        auto p = aiRun();
        p.useTools = true;
        const bool started = s.svc->startFromPlanText(QString::fromUtf8(kPlan), p, model);
        s.ended();
        QVERIFY(lists.ok);
        QCOMPARE(model->requests.load(), atTheStart ? 0 : 1);
        QCOMPARE(started, !atTheStart);
        const QString said = s.svc->statusText();
        if (atTheStart) {
            QCOMPARE(said, notStarted(song));
            QCOMPARE(kept(song), before);
        } else {
            QVERIFY2(said.startsWith(QStringLiteral("The saved session of this run could not be read (%1), so nothing more was sent. ").arg(kCode)), qPrintable(said));
            QCOMPARE(kept(song).filter("tasks"), before.filter("tasks"));
            QCOMPARE(kept(song).filter("sessions"), before.filter("sessions"));
        }
    }

    // Whole records with as many entries: a run is resumed and ends as before (FR-010).
    void wholeRecordsAsBefore() {
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace");
        QString sent;
        runAndKill(song, 1);
        if (!QTest::currentTestFailed()) setApart(song, kDispatched, &sent);
        Studio s;
        if (!QTest::currentTestFailed()) s.open(song);
        if (QTest::currentTestFailed()) return;
        s.choice = Studio::Choice::Retry;
        auto model = std::make_shared<Mock>();
        QVERIFY2(s.svc->resumeRun(model), qPrintable(s.svc->statusText()));
        s.ended();
        QCOMPARE(s.asked, 1);
        QVERIFY(model->requests.load() > 1);
        QCOMPARE(s.svc->coordinator()->status(), orch::SessionStatus::Completed);
    }
};

MG_QTEST_MAIN(test_mg5313_records_whole, TestMg5313RecordsWhole)
#include "test_mg5313_records_whole.moc"
