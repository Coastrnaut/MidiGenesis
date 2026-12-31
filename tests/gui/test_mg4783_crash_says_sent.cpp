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
#include <future>
#include <memory>
#include <optional>
#include <set>
#include <thread>

#include "composer_session.h"
#include "document.h"
#include "mainwindow.h"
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
    "MGL 1\nCOMPOSITION \"Crash fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";
const QString kResumeKey = QStringLiteral("composer.resume");
const QString kKept = QStringLiteral(" Choose Resume interrupted run to continue it; answered requests are not sent again without asking you.");
const QString kMayPayAgain = QStringLiteral(" Choose Resume interrupted run to continue it. Answers that the song does not hold may be asked and paid for again.");
const QString kNothing = QStringLiteral("nothing was sent");
const QString kRecordDamaged =
    QStringLiteral("The record of an AI run in this song can't be read: requests may have been sent and charged. It can't be resumed.");

QString notStarted(const QString& song, const QString& code) {
    return QStringLiteral("Not started: the records of an earlier AI run in this song can't be read (%1), and that run may have sent requests that were "
                          "charged. The file is %2. Nothing was sent by this start. You can still start offline.")
        .arg(code, QDir::toNativeSeparators(QDir(song).filePath(QString::fromUtf8(ws::kDatabaseFileName))));
}

QString counts(int answered, int open) {
    return QStringLiteral("Requests answered: %1%2.").arg(answered).arg(answered > 0 ? QStringLiteral(" (may have been charged)") : QString()) +
           (open > 0 ? QStringLiteral(" Without a saved answer: %1 (may have been sent and charged).").arg(open) : QString());
}

// MOCK: answers every request except number `holdAt`, which it holds until the process is ended. Not `paid`: a model that is free.
class PaidMock final : public ai::ModelProvider {
public:
    explicit PaidMock(int holdAt, bool paid = true) : holdAt(holdAt), paid_(paid) {}
    std::atomic<int> holdAt;
    std::atomic<int> requests{0};
    std::atomic<bool> held{false};
    std::string name() const override { return "mock-paid"; }
    bool isMock() const override { return !paid_; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::localCompatibleCapabilities(paid_);
        c.requiresConsent = false;
        return c;
    }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        if (++requests == holdAt) {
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

struct Kill {
    int inRequest = 1;  // 0: before the first request leaves
    bool fromBrief = false;
    bool savedSessionFirst = false;  // an offline session was finished and saved before the run
    bool betweenRequests = false;    // after the answer of request `inRequest`, before the next one leaves
    bool afterThePlan = false;       // in the first request after the person rejected the lead's plan
    bool tools = false;
    bool free = false;  // a model that does not charge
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

// Waits until the run's plan awaits the person; its row, or -1.
int waitingPlan(ComposerSessionService& svc) {
    if (!QTest::qWaitFor([&] { return !svc.isRunning(); }, 120000) || !svc.coordinator() ||
        svc.coordinator()->status() != orch::SessionStatus::AwaitingApproval)
        return -1;
    const auto& all = svc.coordinator()->proposals();
    for (std::size_t i = 0; i < all.size(); ++i)
        if (all[i].status == orch::ProposalStatus::Staged) return static_cast<int>(i);
    return -1;
}

// The song folder takes no checkpoint, so no draft can be saved.
const QString kNoSave = QStringLiteral("CREATE TRIGGER mg4783 BEFORE INSERT ON checkpoints BEGIN SELECT RAISE(ABORT, 'full'); END");

ComposerSessionService::StartParams paidRun() {
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.useTools = false;
    p.providerCalls = 32;
    return p;
}
// The lead composer makes a plan first, which the person decides.
ComposerSessionService::StartParams planRun(ComposerSessionService::StartParams p) {
    p.roles = orch::defaultSessionRoles();
    p.roles.insert(p.roles.begin(), orch::kLeadComposerRole);
    p.leadBrief.emplace().durationSeconds = 30;
    return p;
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
    void afterThePlanDecision();
    void anotherKindOfModel();
    void startNotStored();
    void goingOnNotStored();
    void claudeAnswersAreCharged();
    void runRecordUnreadable();
    void resumeWithoutConnection();
    void resumeInADamagedSong();
    void freeRunOfTheSessionTab();
    void briefBeforeTheFirstRequest();
    void damagedRecordKept();
    void freeResumeNotStored();
    void sendRecordsUnreadableAtStart();
    void earlierVersion_data();
    void earlierVersion();
    void childRunsThenWaits();

private:
    void runAndKill(const QString& song, const Kill& at);
    void reopen(const QString& song, QString* said);
    int received_ = 0;  // the requests that the killed studio's mock received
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
    if (at.betweenRequests) env.insert(QStringLiteral("MG_4783_BETWEEN"), QStringLiteral("1"));
    if (at.afterThePlan) env.insert(QStringLiteral("MG_4783_PLAN"), QStringLiteral("1"));
    if (at.tools) env.insert(QStringLiteral("MG_4783_TOOLS"), QStringLiteral("1"));
    if (at.free) env.insert(QStringLiteral("MG_4783_FREE"), QStringLiteral("1"));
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
    received_ = f.readAll().toInt();
    if (!at.afterThePlan) QCOMPARE(received_, at.inRequest);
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
        QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning() && !svc.endNotToldYet(), 120000);
        QTRY_VERIFY_WITH_TIMEOUT(doc.draft(QString::fromUtf8(ws::kSessionDraftKey)).has_value(), 20000);
    }
    const bool between = qEnvironmentVariableIsSet("MG_4783_BETWEEN"), afterPlan = qEnvironmentVariableIsSet("MG_4783_PLAN");
    auto model = std::make_shared<PaidMock>(between || afterPlan ? -1 : hold, !qEnvironmentVariableIsSet("MG_4783_FREE"));
    std::atomic<bool> before{false};
    std::promise<ws::SessionId> session;
    if (between)  // each role looks for its place before its request: the one after request `hold` never finds it
        svc.setDurableLoopTaskResolver([&before, &model, hold, sid = session.get_future().share()](ws::WorkspaceStore& store, std::string_view role) {
            if (model->requests >= hold) {
                before = true;
                std::this_thread::sleep_for(std::chrono::minutes(4));
            }
            return orch::sessionRoleTask(sid.get())(store, role);
        });
    if (hold == 0 && !afterPlan)  // the run is stored as started; its first request waits for its place and never leaves
        svc.setDurableLoopTaskResolver([&before](ws::WorkspaceStore&, std::string_view) -> std::optional<ws::TaskId> {
            before = true;
            std::this_thread::sleep_for(std::chrono::minutes(4));
            return std::nullopt;
        });
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.useTools = qEnvironmentVariableIsSet("MG_4783_TOOLS");
    p.providerCalls = 32;
    p.roles = orch::aiSongSessionRoles();
    if (afterPlan) p = planRun(p);
    if (qEnvironmentVariableIsSet("MG_4783_BRIEF")) {
        p.roles.insert(p.roles.begin(), orch::kLeadComposerRole);
        svc.setProviderSupplier([model] { return ComposerSessionService::ProviderAccess{model, {}, {}}; });
        QVERIFY2(svc.startFromBrief(p), qPrintable(svc.statusText()));
    } else {
        QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), p, model), qPrintable(svc.statusText()));
    }
    if (between) {
        const auto record = Json::parse(doc.draft(kResumeKey).value_or(QString()).toStdString());
        session.set_value(ws::SessionId::parse(record.value()["session"].asString()).value());
    }
    if (afterPlan) {
        const int row = waitingPlan(svc);
        QVERIFY2(row >= 0, qPrintable(svc.statusText()));
        model->holdAt = model->requests + 1;
        QVERIFY2(svc.rejectRow(row), qPrintable(svc.statusText()));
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
    const auto parsed = Json::parse(record.toStdString());
    if (!parsed.ok()) {  // a damaged record names no run
        *said = status->text();
        return;
    }
    const QString run = QString::fromStdString(parsed.value()["run"].asString());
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
    QCOMPARE(said, QStringLiteral("AI run RUN was interrupted before its first save. ") + counts(0, 1) + kKept);
}

void TestMg4783CrashSaysSent::afterAnAnswer() {
    const QString start = QStringLiteral("AI run RUN was interrupted before its first save. ");
    {
        KILL_AND_REOPEN((Kill{3}), said);
        QCOMPARE(said, start + counts(2, 1) + kKept);
    }
    {
        KILL_AND_REOPEN((Kill{2, false, false, true}), said);  // every request was answered: nothing else may have been charged
        QCOMPARE(said, start + counts(2, 0) + kKept);
    }
}

// A session was saved before the run: the line of the restored session does not say "nothing was sent" either.
void TestMg4783CrashSaysSent::restoredSession() {
    KILL_AND_REOPEN((Kill{1, false, true}), said);
    QVERIFY2(said.startsWith(QStringLiteral("Restored the saved composer session")) && said.contains(QStringLiteral("opening it sent nothing.")), qPrintable(said));
    QVERIFY2(said.endsWith(QStringLiteral(" AI run RUN was interrupted. ") + counts(0, 1) + kKept) && !said.contains(kNothing), qPrintable(said));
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
  // Resume reads the same records, so it is not offered, and nothing is promised about answers.
  for (const QString& kind : {QStringLiteral("toolloop.turn_dispatched"), QStringLiteral("toolloop.started")}) {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    runAndKill(song, Kill{1});
    if (QTest::currentTestFailed()) return;
    int changed = 0;
    QVERIFY(sql(song, QStringLiteral("UPDATE events SET payload = 'x' WHERE kind = '%1'").arg(kind), &changed));
    QCOMPARE(changed, 1);
    QString said;
    reopen(song, &said);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(!said.contains(QStringLiteral("answered requests are not sent again")), qPrintable(said));
    QVERIFY2(said.contains(QStringLiteral("Some records of sent requests in this song can't be read (ws.toolloop.integrity): this run may have sent requests that were charged.")), qPrintable(said));
    QVERIFY2(said.contains(QStringLiteral("It can't be resumed: the run's records cannot be read (ws.toolloop.integrity).")) &&
                 !said.contains(QStringLiteral("Choose Resume interrupted run")),
             qPrintable(said));
    QVERIFY2(!said.contains(kNothing), qPrintable(said));
  }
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

// An older program reads the run record: the format's name and every field it knows are as before, and the others are
// "requests" and the model's name and kind. A reader passes over a field that it does not know: shown with one that this version does not know either.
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
    QVERIFY(others == (std::set<std::string>{"requests", "model", "provider"}));  // the last two: MG-4765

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
    // No promise about answers that the song does not hold.
    QCOMPARE(said, QStringLiteral("AI run RUN was interrupted before its first save. ") + sentence + kMayPayAgain);
}

// The first part of the run ended when its plan waited; a crash in the part after the decision is said like any other.
void TestMg4783CrashSaysSent::afterThePlanDecision() {
    KILL_AND_REOPEN((Kill{0, false, false, false, true}), said);
    QVERIFY(received_ >= 2);
    QVERIFY2(said.contains(QStringLiteral(" AI run RUN was interrupted. ") + counts(received_ - 1, 1)), qPrintable(said));
}

// A paid run that goes on with a free model: its records are no longer complete, so the record does not say that they are.
void TestMg4783CrashSaysSent::anotherKindOfModel() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    Kill at{0};
    at.tools = true;
    runAndKill(song, at);
    if (QTest::currentTestFailed()) return;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(song).ok());
    ComposerSessionService svc(&doc);
    svc.setReplacePrompter([](int) { return true; });
    svc.restoreFromWorkspace();
    const auto field = [&doc] { return Json::parse(doc.draft(kResumeKey).value_or(QString()).toStdString()).value(); };
    QCOMPARE(field()["requests"].asString(), std::string("recorded"));
    QVERIFY2(svc.resumeRun(std::make_shared<PaidMock>(-1, false)), qPrintable(svc.statusText()));
    QVERIFY(!field().contains("requests"));
    QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning() && !svc.endNotToldYet(), 120000);
}

// The song can't store that a paid run starts: it does not start, and the run before it stays the one that is named.
void TestMg4783CrashSaysSent::startNotStored() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    runAndKill(song, Kill{1});
    if (QTest::currentTestFailed()) return;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(song).ok());
        ComposerSessionService svc(&doc);
        svc.setReplacePrompter([](int) { return true; });
        svc.restoreFromWorkspace();
        const QString earlier = svc.resumeInfo().runId;
        QVERIFY(!earlier.isEmpty());
        QVERIFY(sql(song, kNoSave));
        auto model = std::make_shared<PaidMock>(-1);
        auto p = paidRun();
        p.roles = orch::aiSongSessionRoles();
        const bool started = svc.startFromPlanText(QString::fromUtf8(kPlan), p, model);
        QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning() && !svc.endNotToldYet(), 120000);
        QCOMPARE(model->requests.load(), 0);
        QVERIFY(!started);
        QVERIFY2(svc.statusText().startsWith(QStringLiteral("Not started: the song could not store that this run starts")) &&
                     svc.statusText().endsWith(QStringLiteral("Nothing was sent.")), qPrintable(svc.statusText()));
        QCOMPARE(svc.resumeInfo().runId, earlier);
        QVERIFY(sql(song, QStringLiteral("DROP TRIGGER mg4783")));
    }
    QString said;
    reopen(song, &said);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(said.contains(counts(0, 1)), qPrintable(said));
}

// The person decides the plan, but the song can't store that the paid run goes on: nothing more is sent.
void TestMg4783CrashSaysSent::goingOnNotStored() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(song).ok());
    ComposerSessionService svc(&doc);
    svc.setReplacePrompter([](int) { return true; });
    auto model = std::make_shared<PaidMock>(-1);
    QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), planRun(paidRun()), model), qPrintable(svc.statusText()));
    const int row = waitingPlan(svc);
    QVERIFY2(row >= 0, qPrintable(svc.statusText()));
    const int before = model->requests;
    QVERIFY(before > 0);
    QVERIFY(sql(song, kNoSave));
    (void)svc.rejectRow(row);
    QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning() && !svc.endNotToldYet(), 120000);
    QCOMPARE(model->requests.load(), before);
    QVERIFY2(svc.statusText().contains(QStringLiteral("The song could not store that the run goes on")) &&
                 svc.statusText().contains(QStringLiteral("so nothing more was sent.")), qPrintable(svc.statusText()));
    QVERIFY(sql(song, QStringLiteral("DROP TRIGGER mg4783")));
}

// Of the Claude API it is known that an answer is charged; of another server (the other tests) it is not.
void TestMg4783CrashSaysSent::claudeAnswersAreCharged() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    runAndKill(song, Kill{2, false, false, true});
    if (QTest::currentTestFailed()) return;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(song).ok());
        Json record = Json::parse(doc.draft(kResumeKey).value_or(QString()).toStdString()).value();
        QCOMPARE(record["provider"].asString(), std::string("local-compatible"));
        record["provider"] = Json("claude");
        QVERIFY(doc.saveDraftOn(doc.activeBranchId(), kResumeKey, QString::fromStdString(record.dump())).ok());
    }
    QString said;
    reopen(song, &said);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(said, QStringLiteral("AI run RUN was interrupted before its first save. Requests answered: 2 (charged).") + kKept);
}

// The run's own record is damaged: that is said, never "nothing was sent", with and without a saved session of an offline run.
void TestMg4783CrashSaysSent::runRecordUnreadable() {
    for (const bool saved : {false, true}) {
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace");
        runAndKill(song, Kill{1, false, saved});
        if (QTest::currentTestFailed()) return;
        {
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(song).ok());
            QVERIFY(doc.saveDraftOn(doc.activeBranchId(), kResumeKey, QStringLiteral("not a record")).ok());
        }
        QString said;
        reopen(song, &said);
        if (QTest::currentTestFailed()) return;
        if (saved)
            QVERIFY2(said.contains(QStringLiteral("opening it sent nothing.")) && said.endsWith(QLatin1Char(' ') + kRecordDamaged) && !said.contains(kNothing), qPrintable(said));
        else
            QCOMPARE(said, kRecordDamaged);
    }
}

// Resume while no model can be used (ruling 344): the run does not go on offline, and stays the interrupted run that it is.
void TestMg4783CrashSaysSent::resumeWithoutConnection() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    runAndKill(song, Kill{2, false, false, true});
    if (QTest::currentTestFailed()) return;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(song).ok());
        ComposerSessionService svc(&doc);
        svc.setReplacePrompter([](int) { return true; });
        svc.setProviderSupplier([] { return ComposerSessionService::ProviderAccess{nullptr, {}, QStringLiteral("no connection")}; });
        svc.restoreFromWorkspace();
        const auto record = doc.draft(kResumeKey);
        const bool resumed = svc.resumeRun();
        QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning() && !svc.endNotToldYet(), 120000);
        QVERIFY(!resumed);
        QVERIFY2(svc.statusText().startsWith(QStringLiteral("Not resumed: ")) && svc.statusText().contains(QStringLiteral(" can't be used now. The run is kept.")),
                 qPrintable(svc.statusText()));
        QVERIFY(doc.draft(kResumeKey) == record);
        QVERIFY(svc.resumeInfo().available);
    }
    QString said;
    reopen(song, &said);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(said, QStringLiteral("AI run RUN was interrupted before its first save. ") + counts(2, 0) + kKept);
}

// MG-4707 FR-009 (outside reading W2): an older version of the song is damaged, so the song opens read-only; the run's own records are whole.
// Resume sends nothing and names the damage and what helps, not another window or folder.
void TestMg4783CrashSaysSent::resumeInADamagedSong() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(song).ok());
        QVERIFY(doc.apply(QStringLiteral("a second version"), [](Composition& c) {
            c.title = "Second";
            return okStatus();
        }));
        QVERIFY(doc.flushAutosave());
    }
    runAndKill(song, Kill{2, false, false, true});
    if (QTest::currentTestFailed()) return;
    int changed = 0;
    QVERIFY(sql(song, QStringLiteral("UPDATE blobs SET data = zeroblob(length(data)) WHERE hash = (SELECT score_hash FROM revisions ORDER BY sequence LIMIT 1)"), &changed));
    QCOMPARE(changed, 1);
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(song).ok());
    QVERIFY(doc.workspaceReadOnly() && !doc.songDamage().problems.isEmpty());
    ComposerSessionService svc(&doc);
    svc.setReplacePrompter([](int) { return true; });
    svc.restoreFromWorkspace();
    QVERIFY2(svc.resumeInfo().available, qPrintable(svc.resumeInfo().reason));
    const auto record = doc.draft(kResumeKey);
    auto model = std::make_shared<PaidMock>(-1);
    const bool resumed = svc.resumeRun(model);
    QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning() && !svc.endNotToldYet(), 120000);
    QVERIFY(!resumed);
    QCOMPARE(model->requests.load(), 0);
    const QString said = svc.statusText();
    QVERIFY2(said.startsWith(QStringLiteral("Not resumed: the song file is damaged (")), qPrintable(said));
    QVERIFY2(said.contains(QStringLiteral("File > Restore Backup as New Workspace")) && said.contains(QStringLiteral("Edit > Save Recovery Copy")) &&
                 said.endsWith(QStringLiteral("Nothing was sent.")) && !said.contains(QStringLiteral("another window")),
             qPrintable(said));
    QVERIFY(doc.draft(kResumeKey) == record);
}

// A model that does not charge, started in the Session tab: the run has no saved session, but it is named after a crash.
void TestMg4783CrashSaysSent::freeRunOfTheSessionTab() {
    const QString sentence = QStringLiteral("Requests may have been sent; its model does not charge. It can't be resumed: a run of a model that does not "
                                            "charge, started in the Session tab, has no Resume.");
    for (const bool saved : {false, true}) {
        Kill at{1, false, saved};
        at.free = true;
        KILL_AND_REOPEN(at, said);
        if (saved)
            QVERIFY2(said.endsWith(QStringLiteral(" AI run RUN was interrupted. ") + sentence) && !said.contains(kNothing), qPrintable(said));
        else
            QCOMPARE(said, QStringLiteral("AI run RUN was interrupted before its first save. ") + sentence);
    }
}

// Nothing was sent and there is no Resume: both are said.
void TestMg4783CrashSaysSent::briefBeforeTheFirstRequest() {
    KILL_AND_REOPEN((Kill{0, true}), said);
    QCOMPARE(said, QStringLiteral("AI run RUN was interrupted before its first save; nothing was sent. It can't be resumed: a run that was started from a "
                                  "brief has no Resume."));
}

// A new run, with a model that charges or a free one, does not start and does not replace a run record that can't be read: that one may
// name charged requests.
void TestMg4783CrashSaysSent::damagedRecordKept() {
    for (const bool charges : {true, false}) {
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace");
        runAndKill(song, Kill{1});
        if (QTest::currentTestFailed()) return;
        {
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(song).ok());
            QVERIFY(doc.saveDraftOn(doc.activeBranchId(), kResumeKey, QStringLiteral("not a record")).ok());
            ComposerSessionService svc(&doc);
            svc.setReplacePrompter([](int) { return true; });
            svc.restoreFromWorkspace();
            auto model = std::make_shared<PaidMock>(-1, charges);
            auto p = paidRun();
            p.roles = orch::aiSongSessionRoles();
            const bool started = svc.startFromPlanText(QString::fromUtf8(kPlan), p, model);
            QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning() && !svc.endNotToldYet(), 120000);
            QVERIFY(!started);
            QCOMPARE(model->requests.load(), 0);
            QCOMPARE(svc.statusText(), notStarted(song, QStringLiteral("composer.resume")));
            QCOMPARE(doc.draft(kResumeKey).value_or(QString()), QStringLiteral("not a record"));
        }  // the studio closes and saves what is open
        QString said;
        reopen(song, &said);
        if (QTest::currentTestFailed()) return;
        QCOMPARE(said, kRecordDamaged);
    }
}

// A send record of the earlier run can't be read: a new paid run would store its answers beside it, so it does not start.
void TestMg4783CrashSaysSent::sendRecordsUnreadableAtStart() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    runAndKill(song, Kill{1});
    if (QTest::currentTestFailed()) return;
    QVERIFY(sql(song, QStringLiteral("UPDATE events SET payload = 'x' WHERE kind = 'toolloop.turn_dispatched'")));
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(song).ok());
    ComposerSessionService svc(&doc);
    svc.setReplacePrompter([](int) { return true; });
    svc.restoreFromWorkspace();
    const auto record = doc.draft(kResumeKey);
    auto model = std::make_shared<PaidMock>(-1);
    auto p = paidRun();
    p.roles = orch::aiSongSessionRoles();
    const bool started = svc.startFromPlanText(QString::fromUtf8(kPlan), p, model);
    QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning() && !svc.endNotToldYet(), 120000);
    QVERIFY(!started);
    QCOMPARE(model->requests.load(), 0);
    QCOMPARE(svc.statusText(), notStarted(song, QStringLiteral("ws.toolloop.integrity")));
    QVERIFY(doc.draft(kResumeKey) == record);
}

// The stored record still names the paid run: a free model does not go on with it when that can't be changed.
void TestMg4783CrashSaysSent::freeResumeNotStored() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    Kill at{0};
    at.tools = true;
    runAndKill(song, at);
    if (QTest::currentTestFailed()) return;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(song).ok());
    ComposerSessionService svc(&doc);
    svc.setReplacePrompter([](int) { return true; });
    svc.restoreFromWorkspace();
    QVERIFY(sql(song, kNoSave));
    auto model = std::make_shared<PaidMock>(-1, false);
    const bool resumed = svc.resumeRun(model);
    QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning() && !svc.endNotToldYet(), 120000);
    QVERIFY(!resumed);
    QCOMPARE(model->requests.load(), 0);
    QVERIFY2(svc.statusText().startsWith(QStringLiteral("Not started: the song could not store that this run starts")), qPrintable(svc.statusText()));
    QVERIFY(svc.resumeInfo().available);
    QVERIFY(sql(song, QStringLiteral("DROP TRIGGER mg4783")));
}

MG_QTEST_MAIN(test_mg4783_crash_says_sent, TestMg4783CrashSaysSent)
#include "test_mg4783_crash_says_sent.moc"
