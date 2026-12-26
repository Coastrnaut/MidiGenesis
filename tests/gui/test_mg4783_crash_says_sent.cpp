// MG-4783: after a crash the Session tab says what the interrupted AI run sent. A second studio process starts a run with a
// MOCK that counts as a model that costs money (no network, no key, no real model), and is ended by force at a named point.
// This test then opens the song folder in the studio window (offscreen) and reads the status that the person sees.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QProcess>
#include <QSaveFile>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <chrono>
#include <memory>
#include <optional>
#include <set>
#include <thread>

#include "composer_session.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/orchestration/durable_role_loops.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {

const char* kPlan =
    "MGL 1\nCOMPOSITION \"Crash fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";
const QString kResumeKey = QStringLiteral("composer.resume");
const QString kNothing = QStringLiteral("nothing was sent");

QString counts(int answered, int open) {
    return QStringLiteral("Requests answered: %1. Without a saved answer: %2; these may have been sent and charged.").arg(answered).arg(open);
}

// MOCK: answers every request except number `holdAt`, which it holds until the process is ended.
class PaidMock final : public ai::ModelProvider {
public:
    explicit PaidMock(int holdAt) : holdAt_(holdAt) {}
    std::atomic<int> requests{0};
    std::atomic<bool> held{false};
    std::string name() const override { return "mock-paid"; }
    bool isMock() const override { return false; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::localCompatibleCapabilities(true);
        c.requiresConsent = false;
        return c;
    }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        if (++requests == holdAt_) {
            held = true;
            std::this_thread::sleep_for(std::chrono::minutes(4));
        }
        ai::StructuredResponse r;
        r.ok = true;
        r.providerName = name();
        r.usage = {10, 5, 0, 0, true};
        r.text = R"({"commentary":"Checked the song."})";
        r.stopReason = ai::StopReason::EndTurn;
        return r;
    }

private:
    int holdAt_;
};

struct Kill {
    int inRequest = 1;  // 0: before the first request leaves
    bool fromBrief = false;
    bool savedSessionFirst = false;  // an offline session was finished and saved before the run
};

// The song folder's database as another program sees it.
bool sql(const QString& song, const QString& statement, int* changed = nullptr) {
    bool ok = false;
    {
        auto db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4783"));
        db.setDatabaseName(QDir(song).filePath(QString::fromUtf8(ws::kDatabaseFileName)));
        if (db.open()) {
            QSqlQuery query(db);
            ok = query.exec(statement);
            if (changed) *changed = query.numRowsAffected();
        }
        db.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg4783"));
    return ok;
}

}  // namespace

class TestMg4783CrashSaysSent : public QObject {
    Q_OBJECT
private slots:
    void beforeTheFirstRequest();
    void requestOnItsWay();
    void afterAnAnswer();
    void restoredSession();
    void songChangedSince();
    void startedFromABrief();
    void recordsUnreadable();
    void savedSessionUnreadable();
    void olderProgramReadsTheRecord();
    void earlierVersion_data();
    void earlierVersion();
    void childRunsThenWaits();

private:
    void runAndKill(const QString& song, const Kill& at);
    void reopen(const QString& song, QString* said);
};

// Starts the studio process and ends it by force when it says that it reached the point.
void TestMg4783CrashSaysSent::runAndKill(const QString& song, const Kill& at) {
    const QString ready = song + QStringLiteral(".ready");
    QProcess child;
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("MG_4783_SONG"), song);
    env.insert(QStringLiteral("MG_4783_HOLD"), QString::number(at.inRequest));
    if (at.fromBrief) env.insert(QStringLiteral("MG_4783_BRIEF"), QStringLiteral("1"));
    if (at.savedSessionFirst) env.insert(QStringLiteral("MG_4783_SAVED"), QStringLiteral("1"));
    child.setProcessEnvironment(env);
    child.setProcessChannelMode(QProcess::ForwardedChannels);
    child.start(QCoreApplication::applicationFilePath(), {QStringLiteral("test_mg4783_crash_says_sent"), QStringLiteral("childRunsThenWaits")});
    QVERIFY2(child.waitForStarted(30000), qPrintable(child.errorString()));
    QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(ready) || child.state() == QProcess::NotRunning, 180000);
    QVERIFY2(QFile::exists(ready), "the child studio ended before it reached the point");
    child.kill();  // no save, no close, no destructor
    QVERIFY(child.waitForFinished(30000));
    QFile f(ready);
    QVERIFY(f.open(QIODevice::ReadOnly));
    QCOMPARE(f.readAll().toInt(), at.inRequest);  // the requests the mock received
}

void TestMg4783CrashSaysSent::childRunsThenWaits() {
    const QString song = qEnvironmentVariable("MG_4783_SONG");
    if (song.isEmpty()) QSKIP("started only by runAndKill");
    const int hold = qEnvironmentVariableIntValue("MG_4783_HOLD");
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(song).ok());
    ComposerSessionService svc(&doc);
    svc.setReplacePrompter([](int) { return true; });
    if (qEnvironmentVariableIsSet("MG_4783_SAVED")) {
        QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), {}), qPrintable(svc.statusText()));
        QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning(), 120000);
        QVERIFY(doc.draft(QString::fromUtf8(ws::kSessionDraftKey)).has_value());
    }
    auto model = std::make_shared<PaidMock>(hold);
    std::atomic<bool> before{false};
    if (hold == 0)  // the run is stored as started; its first request waits for its place and never leaves
        svc.setDurableLoopTaskResolver([&before](ws::WorkspaceStore&, std::string_view) -> std::optional<ws::TaskId> {
            before = true;
            std::this_thread::sleep_for(std::chrono::minutes(4));
            return std::nullopt;
        });
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.useTools = false;
    p.providerCalls = 32;
    p.roles = orch::aiSongSessionRoles();
    if (qEnvironmentVariableIsSet("MG_4783_BRIEF")) {
        svc.setProviderSupplier([model] { return ComposerSessionService::ProviderAccess{model, {}, {}}; });
        QVERIFY2(svc.startFromBrief(p), qPrintable(svc.statusText()));
    } else {
        QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), p, model), qPrintable(svc.statusText()));
    }
    QTRY_VERIFY_WITH_TIMEOUT(before.load() || model->held.load(), 120000);
    QSaveFile f(song + QStringLiteral(".ready"));
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(QByteArray::number(model->requests.load()));
    QVERIFY(f.commit());
    std::this_thread::sleep_for(std::chrono::minutes(3));
    QFAIL("the child studio was not killed");
}

// Opens the song in the studio window and gives the status of the Session tab, with RUN for the run's name. Opening asks for no provider and changes nothing.
void TestMg4783CrashSaysSent::reopen(const QString& song, QString* said) {
    QString alone, record;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(song).ok());
        record = doc.draft(kResumeKey).value_or(QString());
        QVERIFY(!record.isEmpty());
        ComposerSessionService svc(&doc);
        int asked = 0;
        svc.setProviderSupplier([&asked] {
            ++asked;
            return ComposerSessionService::ProviderAccess{};
        });
        svc.restoreFromWorkspace();
        QCOMPARE(asked, 0);
        QCOMPARE(doc.draft(kResumeKey).value_or(QString()), record);
        alone = svc.statusText();
    }
    const QDir settings(QFileInfo(song).absolutePath());
    MainWindow::Options o;
    o.settingsFile = settings.filePath("settings.ini");
    o.journalPath = settings.filePath("recovery.mgj");
    o.libraryPath = settings.filePath("library.sqlite");
    o.extensionDir = settings.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = song;
    MainWindow w(o);
    w.show();
    auto* status = w.composerSession()->findChild<QLabel*>(QStringLiteral("sessionStatus"));
    QVERIFY(status);
    QTRY_COMPARE_WITH_TIMEOUT(status->text(), alone, 20000);  // the second opening says the same
    const QString run = QString::fromStdString(Json::parse(record.toStdString()).value()["run"].asString());
    QVERIFY2(!run.isEmpty() && status->text().contains(QStringLiteral("AI run %1 was interrupted").arg(run)), qPrintable(status->text()));
    *said = status->text().replace(run, QStringLiteral("RUN"));
}

#define KILL_AND_REOPEN(at, said)                     \
    QTemporaryDir d;                                  \
    const QString song = d.filePath("song.mgworkspace"); \
    runAndKill(song, at);                             \
    if (QTest::currentTestFailed()) return;           \
    QString said;                                     \
    reopen(song, &said);                              \
    if (QTest::currentTestFailed()) return

void TestMg4783CrashSaysSent::beforeTheFirstRequest() {
    KILL_AND_REOPEN((Kill{0}), said);
    QCOMPARE(said, QStringLiteral("AI run RUN was interrupted before its first save; nothing was sent. Choose Resume interrupted run to continue it."));
}

void TestMg4783CrashSaysSent::requestOnItsWay() {
    KILL_AND_REOPEN((Kill{1}), said);
    QCOMPARE(said, QStringLiteral("AI run RUN was interrupted before its first save. ") + counts(0, 1) +
                       QStringLiteral(" Choose Resume interrupted run to continue it; answered requests are not sent again."));
}

void TestMg4783CrashSaysSent::afterAnAnswer() {
    KILL_AND_REOPEN((Kill{3}), said);
    QVERIFY2(said.contains(counts(2, 1)) && said.contains(QStringLiteral("Resume interrupted run")), qPrintable(said));
    QVERIFY2(!said.contains(kNothing), qPrintable(said));
}

// A session was saved before the run: the line of the restored session does not say "nothing was sent" either.
void TestMg4783CrashSaysSent::restoredSession() {
    KILL_AND_REOPEN((Kill{1, false, true}), said);
    QVERIFY2(said.startsWith(QStringLiteral("Restored the saved composer session")) && said.contains(QStringLiteral("opening it sent nothing.")), qPrintable(said));
    QVERIFY2(said.contains(counts(0, 1)) && !said.contains(kNothing), qPrintable(said));
}

// The run can't be resumed: what it sent is named all the same, with the reason.
void TestMg4783CrashSaysSent::songChangedSince() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    runAndKill(song, Kill{1});
    if (QTest::currentTestFailed()) return;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(song).ok());
        Composition c = doc.comp();
        c.title = "Changed since";
        QVERIFY(doc.setComposition(c, "another title"));
        QVERIFY(!doc.revisionToken().isEmpty());  // stored
    }
    QString said;
    reopen(song, &said);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(said.contains(counts(0, 1)) && said.contains(QStringLiteral("It can't be resumed: the song changed since the run started")), qPrintable(said));
    QVERIFY2(!said.contains(kNothing), qPrintable(said));
}

// A run from the brief keeps no plan to resume; its paid request is found all the same.
void TestMg4783CrashSaysSent::startedFromABrief() {
    KILL_AND_REOPEN((Kill{1, true}), said);
    QVERIFY2(said.contains(counts(0, 1)) && said.contains(QStringLiteral("It can't be resumed: a run that was started from a brief has no Resume")) &&
                 said.contains(QStringLiteral("a new start asks for them again, and they are paid for again.")),
             qPrintable(said));
}

void TestMg4783CrashSaysSent::recordsUnreadable() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    runAndKill(song, Kill{1});
    if (QTest::currentTestFailed()) return;
    int changed = 0;
    QVERIFY(sql(song, QStringLiteral("UPDATE events SET payload = 'x' WHERE kind = 'toolloop.dispatched'"), &changed));
    QCOMPARE(changed, 1);
    QString said;
    reopen(song, &said);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(said.contains(QStringLiteral("Its records of sent requests can't be read (ws.toolloop.integrity): requests may have been sent and charged.")), qPrintable(said));
    QVERIFY2(!said.contains(kNothing), qPrintable(said));
}

// The saved session is damaged and ignored; what the run sent is named all the same.
void TestMg4783CrashSaysSent::savedSessionUnreadable() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    runAndKill(song, Kill{1});
    if (QTest::currentTestFailed()) return;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(song).ok());
        QVERIFY(doc.saveDraftOn(doc.activeBranchId(), QString::fromUtf8(ws::kSessionDraftKey), QStringLiteral("not a session")).ok());
    }
    QString said;
    reopen(song, &said);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(said.startsWith(QStringLiteral("The saved composer session could not be read")) && said.contains(counts(0, 1)), qPrintable(said));
}

// An older program reads the run record: the format's name and every field it knows are as before, and "requests" is the only
// other one. A reader passes over a field that it does not know: shown with one that this version does not know either.
void TestMg4783CrashSaysSent::olderProgramReadsTheRecord() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    runAndKill(song, Kill{1});
    if (QTest::currentTestFailed()) return;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(song).ok());
    auto parsed = Json::parse(doc.draft(kResumeKey).value_or(QString()).toStdString());
    QVERIFY(parsed.ok());
    Json record = parsed.value();
    QCOMPARE(record["schema"].asString(), std::string("mg.composer.resume/1"));
    for (const char* text : {"run", "session", "plan", "origin", "state", "base_token", "base_song", "base_music"})
        QVERIFY2(record.contains(text) && !record[text].asString().empty(), text);
    QVERIFY(record["base_locks"].isArray() && record["params"].isObject());
    std::set<std::string> others;
    for (const auto& [key, value] : record.asObject()) others.insert(key);
    for (const char* known : {"schema", "run", "session", "plan", "origin", "state", "base_token", "base_song", "base_music", "base_locks",
                              "pad_bass_guard", "params"})
        others.erase(known);
    QVERIFY(others == std::set<std::string>{"requests"});

    record["a_newer_field"] = Json("unknown");
    QVERIFY(doc.saveDraftOn(doc.activeBranchId(), kResumeKey, QString::fromStdString(record.dump())).ok());
    ComposerSessionService svc(&doc);
    svc.restoreFromWorkspace();
    QVERIFY2(svc.resumeInfo().available, qPrintable(svc.resumeInfo().reason));
    QCOMPARE(svc.resumeInfo().runId.toStdString(), record["run"].asString());
}

void TestMg4783CrashSaysSent::earlierVersion_data() {
    QTest::addColumn<int>("inRequest");
    QTest::addColumn<QString>("sentence");
    QTest::newRow("no recorded request") << 0 << QStringLiteral("The song does not show whether it sent requests: some may have been sent and charged.");
    QTest::newRow("one recorded request") << 1 << counts(0, 1) + QStringLiteral(" There may be more: not every request was recorded.");
}

// The run record of an earlier version does not say that every request is recorded.
void TestMg4783CrashSaysSent::earlierVersion() {
    QFETCH(int, inRequest);
    QFETCH(QString, sentence);
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    runAndKill(song, Kill{inRequest});
    if (QTest::currentTestFailed()) return;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(song).ok());
        auto record = Json::parse(doc.draft(kResumeKey).value_or(QString()).toStdString());
        QVERIFY(record.ok());
        QCOMPARE(record.value()["requests"].asString(), std::string("recorded"));
        record.value()["requests"] = Json("");
        QVERIFY(doc.saveDraftOn(doc.activeBranchId(), kResumeKey, QString::fromStdString(record.value().dump())).ok());
    }
    QString said;
    reopen(song, &said);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(said.contains(sentence) && !said.contains(kNothing), qPrintable(said));
}

MG_QTEST_MAIN(test_mg4783_crash_says_sent, TestMg4783CrashSaysSent)
#include "test_mg4783_crash_says_sent.moc"
