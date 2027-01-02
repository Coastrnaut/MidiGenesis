// MG-4104: with Offline chosen in the Models panel, the Claude Code route starts no program: compose and the verbs refuse
// before the preview, a preview made earlier refuses at Send, and the factory view refuses before any plan; a program that
// is running when Offline is chosen is ended. The refusal is net.offline and says how to go online again. Offscreen; the
// stand-in claude program only (never the real one); no key; no network.
// Cases:
//   refusesBeforePreview   compose/verbs (prepare and the verb transport), Send of an earlier preview, the factory arm
//   factoryResolversRefuse both factory route resolvers (the Ask view's and the Song factory Run page's) refuse net.offline
//                          and start no program (FR-003)
//   runningProgramEnded, runningCompleteAnswerKept, runningProgramEndedByOtherWindow, runningUsageReadingEndedByOtherWindow,
//   singleSendOfflineJustBeforeStart  a running single send or usage reading ends when Offline is chosen here, stored by
//                          another window, or the settings become unreadable (MG-4227): what arrived is kept, a complete answer
//                          is the result, a stopped one may be charged, nothing is resent
//   noStoredModeOldRoute   a window that never stored a mode keeps the old route (prepare succeeds); picking the Offline
//                          entry the panel already shows stores it, and Claude Code then refuses net.offline
//   plantedModeNotRead     planted fault: a route whose check never reads the mode is caught by the same check
//   sendPressedStartsNothing  reader's gap of af3cac54eb: Send pressed in the dialog on an earlier preview, with no fresh
//                          usage reading, refuses net.offline before reading the usage; every start of the stand-in is
//                          counted (usage reads included) and is 0; readUsage() itself and Find Claude Code in the settings
//                          panel refuse too
//   factoryRouteSendRefusedOffline  MG-4227 US3: a factory route the studio made while online (the Ask view's resolver) is
//                          refused net.offline at its next send after Offline is chosen; the stand-in never starts
//   factoryRunningProgramEndedByOffline, factoryCompleteAnswerKeptOnOffline, factoryAnswerEndedWhileOfflineRead,
//   factoryOfflineJustBeforeStart  MG-4227 layer 2: a running factory send stops and may be charged; a complete answer is
//                          always kept; Offline just before the start starts nothing
#include "mg_test_main.h"
#include <QComboBox>
#include <QSpinBox>
#include <QTableWidget>
#include <QSettings>
#include <QTemporaryDir>
#include <QDir>
#include <QElapsedTimer>
#include <QtTest>
#include <atomic>
#include <map>
#include <thread>

#include "ai_connection_wiring.h"
#include "claude_cli_test_util.h"
#include "cli_route_settings_panel.h"
#include "cli_send_preview.h"
#include "cli_verb_transport.h"
#include "factory_ask_view.h"
#include "factory_panel.h"
#include "factory_run_page.h"
#include <QFile>
#include <QLineEdit>
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/factory.h"
#include "mainwindow.h"
#include "midigenesis/ai/verbs.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/qt/factory_cli_route.h"
#include "midigenesis/qt/netpolicy.h"
#include "panels.h"

using namespace mg;
using namespace mg::qt;
using namespace mg::gui;
using namespace mg::test::cli;

namespace {

class MemoryStore : public CredentialStore {
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return true; }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return "memory (test)"; }
};

MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath("offline-cli.mgworkspace");
    o.credentialStore = std::make_shared<MemoryStore>();
    return o;
}
void storeMode(QTemporaryDir& d, NetworkMode m) {
    QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
    NetworkSettings n = loadNetworkSettings(s);
    n.mode = m;
    saveNetworkSettings(s, n);
    s.sync();
}
CliProgram stand_in(const QString& record, const char* mode) {
    CliProgram p;
    p.program = fakeProgram();
    p.prefixArgs = {fakeName()};
    p.cliVersion = "0.0.0-fake (Claude Code fake)";
    p.fake = true;
    p.environmentSource = cleanEnvironment;
    p.extraEnv = {{"FAKE_CLAUDE_RECORD", record.toStdString()}, {"FAKE_CLAUDE_FIXTURE", fixture("success.jsonl").toStdString()},
                  {"FAKE_CLAUDE_MODE", mode}};
    p.timeoutMs = 60000;
    p.idleTimeoutMs = 60000;
    return p;
}
AiConnectionWiring* wiringOf(MainWindow& w) {
    return w.findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly);
}
// The studio's route, chosen and connected to the stand-in.
std::shared_ptr<CliStudioRoute> connectRoute(MainWindow& w, QTemporaryDir& d, const char* mode = "replay") {
    AiConnectionWiring* wiring = wiringOf(w);
    if (!wiring) return nullptr;
    auto route = wiring->cliRoute();
    if (!route || !route->choose(true).ok()) return nullptr;
    auto s = route->state().settings;
    s.model = "claude-opus-5-5";  // entered by the person; the product holds no model id
    if (!route->setSettings(s).ok()) return nullptr;
    route->setProgram(stand_in(d.filePath("rec.json"), mode));
    return route;
}
// The check under test: with Offline stored, prepare refuses net.offline, says how to go online, and starts no program.
bool refusesOffline(CliStudioRoute& route, QString* why) {
    const int starts = route.programStarts();
    auto p = route.prepare("proj-1", QString(), "ask", std::string(), "make the chorus brighter", mg::ai::SongContent::noSong());
    if (p.ok()) {
        *why = "prepare succeeded with Offline stored";
        return false;
    }
    *why = QString::fromStdString(p.error().code + ": " + p.error().message);
    return p.error().code == "net.offline" && p.error().message.find("Models > Network mode") != std::string::npos &&
           route.programStarts() == starts;
}
ai::UsageReading reading() { return ai::UsageReading{40, 30, QDateTime::currentSecsSinceEpoch(), "entered"}; }

// The text of the complete stand-in stream, as the parser reads it.
QString completeText() {
    ai::CliExpectations e;
    e.model = "claude-opus-5-5";
    return QString::fromStdString(ai::parseCliStream(readAll(fixture("success.jsonl")).toStdString(), e, true).response.text);
}
ai::StructuredRequest factoryRequest(const std::string& model) {
    ai::StructuredRequest req;
    req.content = ai::SongContent::noSong();  // MG-4303: a request that says nothing about the song is refused
    req.model = model;
    req.system = "factory system text";
    req.turns = {{"user", "make the chorus brighter", {}, {}}};
    return req;
}
int linesIn(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? static_cast<int>(f.readAll().count('\n')) : 0;
}

}  // namespace

class TestOfflineStopsClaudeCode : public QObject {
    Q_OBJECT
    const ConsentGiven consentGiven_;  // MG-4672: for the readings on the test's own thread
private:
    // Who makes the network Offline while something runs: this window's Models panel, another window (it stores the mode in the
    // same settings file; this window is not told), or the settings file becoming unreadable.
    enum OfflineBy { ThisWindow, OtherWindow, Unreadable };
    static bool goOffline(MainWindow& w, QTemporaryDir& d, OfflineBy by) {
        if (by == ThisWindow) {
            w.models()->setNetworkMode(NetworkMode::Offline);
            return true;
        }
        if (by == OtherWindow) {
            storeMode(d, NetworkMode::Offline);
            return true;
        }
        const QString file = d.filePath("settings.ini");
        return QFile::remove(file) && QDir().mkpath(file);  // a folder of that name: the settings cannot be read
    }
    struct SingleSend {
        CliSendOutcome out;
        int starts = 0;
        QByteArray stream;  // the kept stream file
        QString reply;      // the kept reply file
    };
    // One single send with a stand-in that writes `fixtureName` and then hangs (limit 60 s); Offline comes once everything it
    // writes has been written. The send must end long before the limit.
    void singleSendThenOffline(const char* fixtureName, OfflineBy by, SingleSend* s) {
        QTemporaryDir d;
        storeMode(d, NetworkMode::ApprovedRemote);
        MainWindow w(opts(d));
        auto route = connectRoute(w, d, "hang");
        QVERIFY(route && route->program());
        CliProgram prog = *route->program();
        const QString count = d.filePath("starts.txt"), mark = d.filePath("replayed.txt");
        prog.extraEnv["FAKE_CLAUDE_COUNT"] = count.toStdString();
        prog.extraEnv["FAKE_CLAUDE_REPLAYED"] = mark.toStdString();
        prog.extraEnv["FAKE_CLAUDE_FIXTURE"] = fixture(fixtureName).toStdString();
        route->setProgram(prog);
        QVERIFY(route->recordConsent("proj-1").ok());
        auto p = route->prepare("proj-1", d.filePath("project"), "ask", std::string(), "make the chorus brighter", mg::ai::SongContent::noSong());
        QVERIFY2(p.ok(), p.ok() ? "" : p.error().code.c_str());
        std::atomic<bool> done{false};
        std::thread sender([&] {
            s->out = route->send(p.value(), reading());
            done = true;
        });
        for (int i = 0; i < 2000 && !QFileInfo::exists(mark); ++i) QTest::qWait(10);
        const bool replayed = QFileInfo::exists(mark);
        const bool stored = goOffline(w, d, by);
        bool ended = false;
        for (int i = 0; i < 800 && !(ended = done.load()); ++i) QTest::qWait(10);
        if (!ended) route->cancel();  // do not leave the stand-in hanging when the check fails
        sender.join();
        QVERIFY2(replayed, "the stand-in did not write its stream in time");
        QVERIFY2(stored, "Offline could not be stored");
        QVERIFY2(ended, "the running Claude Code program was not ended by Offline");
        s->starts = linesIn(count);
        s->stream = readAll(s->out.streamPath);
        s->reply = QString::fromUtf8(readAll(s->out.replyPath));
    }
    // One factory send through the Run page's route with a stand-in that writes `fixtureName` and then hangs; Offline is
    // chosen once everything it writes has been written. The program must end long before the arm's 20 s limit.
    void factorySendThenOffline(const char* fixtureName, ai::factory::SendOutcome* out, int* starts) {
        QTemporaryDir d;
        storeMode(d, NetworkMode::ApprovedRemote);
        MainWindow w(opts(d));
        auto route = connectRoute(w, d, "hang");
        QVERIFY(route && route->program());
        CliProgram prog = *route->program();
        const QString count = d.filePath("starts.txt"), mark = d.filePath("replayed.txt");
        prog.extraEnv["FAKE_CLAUDE_COUNT"] = count.toStdString();
        prog.extraEnv["FAKE_CLAUDE_REPLAYED"] = mark.toStdString();
        prog.extraEnv["FAKE_CLAUDE_FIXTURE"] = fixture(fixtureName).toStdString();
        route->setProgram(prog);
        auto* page = w.findChild<FactoryRunPage*>();
        QVERIFY(page && page->routeResolver());
        ai::factory::Arm arm;
        arm.route = "cli";
        arm.model = "claude-opus-5-5";
        arm.cliVersion = route->program()->cliVersion;
        arm.wallLimitS = 20;
        auto made = page->routeResolver()(arm, std::filesystem::path(d.filePath("run").toStdString()));
        QVERIFY2(made.ok(), made.ok() ? "" : made.error().code.c_str());
        auto sender = made.value()->makeSender();
        QVERIFY(sender);
        const auto attempt = std::filesystem::path(d.filePath("attempt").toStdString());
        std::filesystem::create_directories(attempt);
        std::atomic<bool> done{false};
        std::thread run([&] {
            *out = sender->send(factoryRequest(arm.model), attempt);
            done = true;
        });
        for (int i = 0; i < 1500 && !QFileInfo::exists(mark); ++i) QTest::qWait(10);
        const bool replayed = QFileInfo::exists(mark);
        QElapsedTimer t;
        t.start();
        w.models()->setNetworkMode(NetworkMode::Offline);
        for (int i = 0; i < 2500 && !done.load(); ++i) QTest::qWait(10);
        const qint64 took = t.elapsed();
        run.join();  // the arm's limit ends the stand-in in every case
        *starts = linesIn(count);
        QVERIFY2(replayed, "the stand-in did not write its stream in time");
        QVERIFY2(took < 8000, "the running program was not ended by Offline; it ran to the arm's limit");
    }
    void factoryRouteSendRefusedOfflineWith(bool runPage) {
        QTemporaryDir d;
        storeMode(d, NetworkMode::ApprovedRemote);
        MainWindow w(opts(d));
        auto route = connectRoute(w, d);
        QVERIFY(route && route->program());
        CliProgram prog = *route->program();
        const QString starts = d.filePath("starts.txt");
        prog.extraEnv["FAKE_CLAUDE_COUNT"] = starts.toStdString();
        route->setProgram(prog);
        // The Factory tab's route, made while networking is on (a run that has started).
        // The Ask view's resolver or the Run page's (the two studio resolvers, FR-006).
        auto env = FactoryAskView::envFor(&w);
        auto* page = w.findChild<FactoryRunPage*>();
        QVERIFY(env && env->resolve && page && page->routeResolver());
        const ai::factory::RouteResolver resolve = runPage ? page->routeResolver() : env->resolve;
        ai::factory::Arm arm;
        arm.route = "cli";
        arm.model = "claude-opus-5-5";
        arm.cliVersion = route->program()->cliVersion;
        arm.wallLimitS = 60;
        const QString run = d.filePath("run");
        auto made = resolve(arm, std::filesystem::path(run.toStdString()));
        QVERIFY2(made.ok(), made.ok() ? "" : made.error().code.c_str());
        auto sender = made.value()->makeSender();
        QVERIFY(sender);
        // The person chooses Offline; the run's next send.
        w.models()->setNetworkMode(NetworkMode::Offline);
        ai::StructuredRequest req;
        req.model = arm.model;
        req.system = "factory system text";
        req.turns = {{"user", "make the chorus brighter", {}, {}}};
        const auto attempt = std::filesystem::path(d.filePath("attempt").toStdString());
        std::filesystem::create_directories(attempt);
        const auto out = sender->send(req, attempt);
        QVERIFY(!out.response.ok);
        QCOMPARE(QString::fromStdString(out.response.failure.code), QString("net.offline"));
        QVERIFY(!out.reachedModel.value_or(false));
        QVERIFY2(!QFileInfo::exists(starts), "Claude Code was started by a factory send after Offline was chosen");
    }
private slots:
    void refusesBeforePreview() {
        QTemporaryDir d;
        storeMode(d, NetworkMode::ApprovedRemote);
        MainWindow w(opts(d));
        auto route = connectRoute(w, d);
        QVERIFY(route);
        // A preview made while networking is on.
        auto early = route->prepare("proj-1", QString(), "ask", std::string(), "make the chorus brighter", mg::ai::SongContent::noSong());
        QVERIFY2(early.ok(), early.ok() ? "" : early.error().code.c_str());
        // The person chooses Offline in the Models panel.
        w.models()->setNetworkMode(NetworkMode::Offline);
        QString why;
        QVERIFY2(refusesOffline(*route, &why), qPrintable(why));  // compose and verbs: before the preview
        // The verbs' transport meets the same refusal and opens no preview.
        CliRouteVerbTransport verbs(route, d.filePath("data"), [](CliSendPreviewDialog&) -> std::optional<CliSendOutcome> {
            qWarning("a preview opened while Offline");
            return std::nullopt;
        });
        ai::verbs::VerbRequest req;
        req.content = ai::SongContent::noSong();
        req.verb = ai::verbs::Verb::Ask;
        req.text = "make the chorus brighter";
        const VerbSendResult vr = verbs.send(req);
        QCOMPARE(QString::fromStdString(vr.failureCode), QString("net.offline"));
        // Send of the earlier preview starts nothing.
        QVERIFY(route->recordConsent("proj-1").ok());
        const CliSendOutcome out = route->send(early.value(), reading());
        QCOMPARE(QString::fromStdString(out.decision.code), QString("net.offline"));
        QVERIFY(!out.started);
        // The factory view refuses before any plan.
        auto env = FactoryAskView::envFor(&w);
        QVERIFY(env && env->arm);
        auto arm = env->arm();
        QVERIFY(!arm.ok());
        QCOMPARE(QString::fromStdString(arm.error().code), QString("net.offline"));
        QCOMPARE(route->programStarts(), 0);
        QVERIFY(!QFileInfo::exists(d.filePath("rec.json")));
        qInfo("Offline: prepare, verbs, Send and the factory arm refused net.offline; %d programs started (%s)", route->programStarts(),
              qPrintable(why));
    }
    // FR-003: the two resolvers that turn a planned arm into a Claude Code route. The Ask view's is read from the same env the
    // view uses; the Song factory Run page's is reached through Plan and Start, as the person does it.
    void factoryResolversRefuse() {
        QTemporaryDir d;
        storeMode(d, NetworkMode::ApprovedRemote);
        MainWindow w(opts(d));
        auto route = connectRoute(w, d);
        QVERIFY(route && route->program());
        auto* panel = w.findChild<FactoryPanel*>();
        auto* page = w.findChild<FactoryRunPage*>();
        QVERIFY(panel && page);
        page->setSynchronous(true);
        const QString run = d.filePath("run");
        panel->setRunDir(run);
        auto put = [&](const char* name, const QByteArray& text) {
            QFile f(d.filePath(QString::fromLatin1(name)));
            return f.open(QIODevice::WriteOnly) && f.write(text) == text.size();
        };
        QVERIFY(put("cli-arm.json", QByteArray(R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","cli_version":")") +
                                        QByteArray::fromStdString(route->program()->cliVersion) + "\"}"));
        QVERIFY(put("cells.json", R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"One","brief":"a fast funk song","seed":1}]})"));
        page->findChild<QLineEdit*>(QStringLiteral("factoryArmFile"))->setText(d.filePath("cli-arm.json"));
        page->findChild<QLineEdit*>(QStringLiteral("factoryPoolFile"))->setText(d.filePath("cells.json"));
        QVERIFY2(page->plan(), qPrintable(page->runStateText()));  // planning sends nothing and is allowed offline
        w.models()->setNetworkMode(NetworkMode::Offline);
        QVERIFY(!page->start());
        QCOMPARE(page->lastCode(), QStringLiteral("net.offline"));
        QVERIFY(!QFileInfo::exists(QString::fromStdString(ai::factory::attemptFolder(run.toStdString(), 1, 1).string())));
        // The Ask view's resolver, with an arm that names the connected program.
        auto env = FactoryAskView::envFor(&w);
        QVERIFY(env && env->resolve);
        ai::factory::Arm arm;
        arm.route = "cli";
        arm.model = "claude-opus-5-5";
        arm.cliVersion = route->program()->cliVersion;
        auto r = env->resolve(arm, std::filesystem::path(run.toStdString()));
        QVERIFY(!r.ok());
        QCOMPARE(QString::fromStdString(r.error().code), QString("net.offline"));
        QCOMPARE(route->programStarts(), 0);
        QVERIFY(!QFileInfo::exists(d.filePath("rec.json")));
    }
    // MG-4104 FR-004, MG-4227: a single send that is running when Offline is chosen in this window. Its whole answer has not
    // come (the stream has no result line): the program is ended, what arrived is kept, the send says that it may be charged.
    void runningProgramEnded() {
        SingleSend s;
        singleSendThenOffline("truncated.jsonl", ThisWindow, &s);
        if (QTest::currentTestFailed()) return;
        QVERIFY(s.out.started);
        QVERIFY(!s.out.response.ok);
        QCOMPARE(QString::fromStdString(s.out.response.failure.code), QString("net.offline"));
        QVERIFY2(s.out.response.failure.message.find("may be charged") != std::string::npos, s.out.response.failure.message.c_str());
        QCOMPARE(QString::fromStdString(s.out.callRecord["run_end"].asString()), QString("cancelled"));
        QCOMPARE(QString::fromStdString(s.out.callRecord["failure_code"].asString()), QString("net.offline"));
        QCOMPARE(s.starts, 1);  // nothing resent
        // FR-004: what arrived is kept: the stream is in the song's provider folder and the call record names it.
        // truncated.jsonl (its init line, session "fake-s", and its unfinished assistant message msg_f) was all written before
        // Offline was chosen; both lines must be in the kept stream. (The check looked for success.jsonl's session id, which
        // this stand-in never writes.)
        QVERIFY2(s.stream.contains("\"session_id\":\"fake-s\"") && s.stream.contains("\"id\":\"msg_f\""),
                 "the stream that arrived before Offline was chosen was not kept");
    }
    // MG-4227 (lead, 23 December): the whole answer had come when Offline was chosen: it is the send's result.
    void runningCompleteAnswerKept() {
        for (const OfflineBy by : {ThisWindow, OtherWindow}) {
            SingleSend s;
            singleSendThenOffline("success.jsonl", by, &s);
            if (QTest::currentTestFailed()) return;
            QVERIFY2(s.out.response.ok, s.out.response.failure.code.c_str());
            QCOMPARE(QString::fromStdString(s.out.response.text), completeText());
            QCOMPARE(QString::fromStdString(s.out.callRecord["reply_kept"].asString()), QString("complete_after_offline"));
            QCOMPARE(s.reply, completeText());  // and it is in the song's reply file
            QCOMPARE(s.starts, 1);
        }
    }
    // The hole the reader found: another window stores Offline, or the settings can no longer be read. Nothing in this window
    // is told; its running send stops all the same.
    void runningProgramEndedByOtherWindow() {
        for (const OfflineBy by : {OtherWindow, Unreadable}) {
            SingleSend s;
            singleSendThenOffline("truncated.jsonl", by, &s);
            if (QTest::currentTestFailed()) return;
            QVERIFY(s.out.started && !s.out.response.ok);
            QCOMPARE(QString::fromStdString(s.out.response.failure.code), QString("net.offline"));
            QVERIFY(s.out.response.failure.message.find("may be charged") != std::string::npos);
            QCOMPARE(s.starts, 1);
        }
    }
    // The same for a running usage reading of the studio's route (`-p /usage`, a stand-in that never answers).
    void runningUsageReadingEndedByOtherWindow() {
        for (const OfflineBy by : {OtherWindow, Unreadable}) {
            QTemporaryDir d;
            storeMode(d, NetworkMode::ApprovedRemote);
            MainWindow w(opts(d));
            auto route = connectRoute(w, d, "usage_hang");
            QVERIFY(route && route->program());
            CliProgram prog = *route->program();
            const QString count = d.filePath("starts.txt");
            prog.extraEnv["FAKE_CLAUDE_COUNT"] = count.toStdString();
            route->setProgram(prog);
            route->setUsageReadTimeoutMs(20000);
            std::atomic<bool> done{false};
            Result<ai::UsageReading> r = Error{"x", "x"};
            std::thread reader([&] {
                const ConsentGiven yes;
                r = route->readUsage();
                done = true;
            });
            for (int i = 0; i < 1500 && linesIn(count) == 0; ++i) QTest::qWait(10);
            const int started = linesIn(count);
            QElapsedTimer t;
            t.start();
            const bool stored = goOffline(w, d, by);
            for (int i = 0; i < 2500 && !done.load(); ++i) QTest::qWait(10);
            const qint64 took = t.elapsed();
            reader.join();
            QVERIFY(stored);
            QCOMPARE(started, 1);
            QVERIFY2(took < 8000, "the running usage reading was not ended by Offline; it ran to its limit");
            QVERIFY(!r.ok());
            QCOMPARE(QString::fromStdString(r.error().code), QString("net.offline"));
            QVERIFY2(r.error().message.find("may be charged") != std::string::npos, r.error().message.c_str());
            QCOMPARE(linesIn(count), 1);
        }
    }
    // Offline chosen after Send was pressed and before the program starts: nothing starts, nothing counts, nothing is charged.
    void singleSendOfflineJustBeforeStart() {
        QTemporaryDir d;
        storeMode(d, NetworkMode::ApprovedRemote);
        MainWindow w(opts(d));
        auto route = connectRoute(w, d);
        QVERIFY(route && route->program());
        QVERIFY(route->recordConsent("proj-1").ok());
        auto p = route->prepare("proj-1", d.filePath("project"), "ask", std::string(), "make the chorus brighter", mg::ai::SongContent::noSong());
        QVERIFY2(p.ok(), p.ok() ? "" : p.error().code.c_str());
        std::atomic<int> reads{0};
        route->setOfflineCheck([&] { return ++reads > 1; });  // online at the first look, Offline from the second
        const auto out = route->send(p.value(), reading());
        QVERIFY(!out.started);
        QCOMPARE(QString::fromStdString(out.decision.code), QString("net.offline"));
        QVERIFY2(out.decision.message.find("may be charged") == std::string::npos, out.decision.message.c_str());
        QCOMPARE(route->programStarts(), 0);
        QCOMPARE(route->state().personalCallsStarted, std::int64_t(0));
        QVERIFY(!QFileInfo::exists(d.filePath("rec.json")));
        route->setOfflineCheck({});
    }
    void noStoredModeOldRoute() {
        QTemporaryDir d;  // no network mode stored: the old route
        MainWindow w(opts(d));
        auto route = connectRoute(w, d);
        QVERIFY(route);
        auto p = route->prepare("proj-1", QString(), "ask", std::string(), "make the chorus brighter", mg::ai::SongContent::noSong());
        QVERIFY2(p.ok(), p.ok() ? "" : p.error().code.c_str());
        // MG-4436: the panel names no mode with nothing stored; the person picks Offline: it is stored and Claude Code refuses.
        auto* box = w.findChild<QComboBox*>(QStringLiteral("networkMode"));
        QVERIFY(box);
        QCOMPARE(box->currentIndex(), -1);
        box->setCurrentIndex(box->findData(int(NetworkMode::Offline)));
        QString why;
        QVERIFY2(refusesOffline(*route, &why), qPrintable(why));
    }
    void plantedModeNotRead() {
        QTemporaryDir d;
        storeMode(d, NetworkMode::Offline);
        MainWindow w(opts(d));
        auto route = connectRoute(w, d);
        QVERIFY(route);
        QString why;
        QVERIFY2(refusesOffline(*route, &why), qPrintable(why));
        // Planted fault: the route never reads the stored mode (the fault this feature removes).
        route->setOfflineCheck([] { return false; });
        QVERIFY2(!refusesOffline(*route, &why), "planted fault (the mode not read) not caught");
        qInfo("planted fault (the network mode not read by the Claude Code route): caught (%s)", qPrintable(why));
    }
    void sendPressedStartsNothing() {
        QTemporaryDir d;
        storeMode(d, NetworkMode::ApprovedRemote);
        MainWindow w(opts(d));
        auto route = connectRoute(w, d);
        QVERIFY(route && route->program());
        // Every start of the stand-in, a usage read included, appends one line here.
        CliProgram prog = *route->program();
        const QString starts = d.filePath("starts.txt");
        prog.extraEnv["FAKE_CLAUDE_COUNT"] = starts.toStdString();
        prog.extraEnv["FAKE_CLAUDE_USAGE_FIXTURE"] = fixture("usage_ok.txt").toStdString();
        route->setProgram(prog);
        auto early = route->prepare("proj-1", QString(), "ask", std::string(), "make the chorus brighter", mg::ai::SongContent::noSong());
        QVERIFY2(early.ok(), early.ok() ? "" : early.error().code.c_str());
        QVERIFY(route->recordConsent("proj-1").ok());  // so nothing but the mode stands between Send and the usage read
        w.models()->setNetworkMode(NetworkMode::Offline);

        // The person presses Send in the dialog of the earlier preview; there is no fresh usage reading.
        CliSendPreviewDialog dlg(*route, early.value(), nullptr, [](const QString&) {
            qWarning("consent asked while Offline");
            return false;
        });
        QCOMPARE(dlg.pressSend(), QString("net.offline"));
        QVERIFY2(!QFileInfo::exists(starts), "Claude Code was started (a usage read) after Offline was chosen");
        // Every caller of the usage read meets the same refusal.
        auto r = route->readUsage();
        QVERIFY(!r.ok());
        QCOMPARE(QString::fromStdString(r.error().code), QString("net.offline"));
        // Find Claude Code in the settings panel starts nothing either.
        int finds = 0;
        CliRouteSettingsPanel panel(route, [&finds](const QString&) -> std::optional<CliProgram> {
            ++finds;
            return std::nullopt;
        });
        QVERIFY(panel.findProgram().contains(QStringLiteral("net.offline")));
        QCOMPARE(finds, 0);
        QVERIFY(route->program());  // the program found before is kept: nothing was looked up
        QVERIFY2(!QFileInfo::exists(starts), "Claude Code was started after Offline was chosen");
        QCOMPARE(route->programStarts(), 0);
    }
    void factoryRouteSendRefusedOffline() { factoryRouteSendRefusedOfflineWith(false); }  // the Ask view
    void factoryRunPageSendRefusedOffline() { factoryRouteSendRefusedOfflineWith(true); }  // the Run page (MG-4227 T019)
    // MG-4227 (lead decision 23-12, MG-4104): settings that cannot be read count as Offline for Claude Code too. A route made
    // while Approved remote is stored; the settings file is then replaced by a folder of the same name (it can no longer be read);
    // the next factory send is refused net.offline and the stand-in is never started.
    void factoryUnreadableSettingsRefused() {
        QTemporaryDir d;
        storeMode(d, NetworkMode::ApprovedRemote);
        MainWindow w(opts(d));
        auto route = connectRoute(w, d);
        QVERIFY(route && route->program());
        CliProgram prog = *route->program();
        const QString starts = d.filePath("starts.txt");
        prog.extraEnv["FAKE_CLAUDE_COUNT"] = starts.toStdString();
        route->setProgram(prog);
        auto* page = w.findChild<FactoryRunPage*>();
        QVERIFY(page && page->routeResolver());
        ai::factory::Arm arm;
        arm.route = "cli";
        arm.model = "claude-opus-5-5";
        arm.cliVersion = route->program()->cliVersion;
        arm.wallLimitS = 20;
        auto made = page->routeResolver()(arm, std::filesystem::path(d.filePath("run").toStdString()));
        QVERIFY2(made.ok(), made.ok() ? "" : made.error().code.c_str());
        auto sender = made.value()->makeSender();
        QVERIFY(sender);
        const QString file = d.filePath("settings.ini");
        QVERIFY(QFile::remove(file));
        QVERIFY(QDir().mkpath(file));  // a folder: the settings can no longer be read
        ai::StructuredRequest req;
        req.model = arm.model;
        req.system = "factory system text";
        req.turns = {{"user", "make the chorus brighter", {}, {}}};
        const auto attempt = std::filesystem::path(d.filePath("attempt").toStdString());
        std::filesystem::create_directories(attempt);
        const auto out = sender->send(req, attempt);
        QVERIFY(!out.response.ok);
        QCOMPARE(QString::fromStdString(out.response.failure.code), QString("net.offline"));
        QVERIFY2(!QFileInfo::exists(starts), "Claude Code was started although the settings could not be read");
    }
    // MG-4227 layer 2 (FR-008): a factory send whose Claude Code program is running and has not given its whole answer (the
    // stand-in writes a stream with no result line and hangs) is ended when Offline is chosen: the send returns net.offline
    // long before the arm's 20 s limit, says that it may be charged, and the program is not started again.
    void factoryRunningProgramEndedByOffline() {
        ai::factory::SendOutcome out;
        int starts = 0;
        factorySendThenOffline("truncated.jsonl", &out, &starts);
        if (QTest::currentTestFailed()) return;
        QVERIFY(!out.response.ok);
        QCOMPARE(QString::fromStdString(out.response.failure.code), QString("net.offline"));
        QVERIFY2(out.response.failure.message.find("may be charged") != std::string::npos, out.response.failure.message.c_str());
        QVERIFY(out.reachedModel.value_or(false));
        QCOMPARE(starts, 1);  // started once, never again
    }
    // The Song factory Run page (FR-008): Offline while song 1 runs. Song 1 is "uncertain" (it may be charged), song 2 is not
    // touched, the run is paused by name, and Rerun of song 1 asks first; No starts nothing.
    void runPageStoppedSongAsksBeforeRerun() {
        QTemporaryDir d;
        storeMode(d, NetworkMode::ApprovedRemote);
        MainWindow w(opts(d));
        auto route = connectRoute(w, d, "hang");
        QVERIFY(route && route->program());
        CliProgram prog = *route->program();
        const QString count = d.filePath("starts.txt"), mark = d.filePath("replayed.txt");
        prog.extraEnv["FAKE_CLAUDE_COUNT"] = count.toStdString();
        prog.extraEnv["FAKE_CLAUDE_REPLAYED"] = mark.toStdString();
        prog.extraEnv["FAKE_CLAUDE_FIXTURE"] = fixture("truncated.jsonl").toStdString();
        route->setProgram(prog);
        auto* panel = w.findChild<FactoryPanel*>();
        auto* page = w.findChild<FactoryRunPage*>();
        QVERIFY(panel && page);
        const QString run = d.filePath("run");
        panel->setRunDir(run);
        auto put = [&](const char* name, const QByteArray& text) {
            QFile f(d.filePath(QString::fromLatin1(name)));
            return f.open(QIODevice::WriteOnly) && f.write(text) == text.size();
        };
        QVERIFY(put("cli-arm.json", QByteArray(R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","wall_limit_s":60,"cli_version":")") +
                                        QByteArray::fromStdString(route->program()->cliVersion) + "\"}"));
        QVERIFY(put("cells.json", R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"One","brief":"a fast funk song","seed":1},
                                      {"number":2,"title":"Two","brief":"a slow funk song","seed":2}]})"));
        page->findChild<QLineEdit*>(QStringLiteral("factoryArmFile"))->setText(d.filePath("cli-arm.json"));
        page->findChild<QLineEdit*>(QStringLiteral("factoryPoolFile"))->setText(d.filePath("cells.json"));
        page->findChild<QSpinBox*>(QStringLiteral("factoryJobs"))->setValue(1);
        QVERIFY2(page->plan(), qPrintable(page->runStateText()));
        QVERIFY2(page->approve(), qPrintable(page->runStateText()));
        const auto runPath = std::filesystem::path(run.toStdString());
        QVERIFY(ai::factory::writeUsage(runPath, 10, 20, QDateTime::currentSecsSinceEpoch()).ok());
        QTest::qWait(1100);  // the send starts at least one second after the reading
        QSignalSpy ended(page, &FactoryRunPage::finished);
        QVERIFY2(page->start(), qPrintable(page->runStateText()));
        for (int i = 0; i < 2000 && !QFileInfo::exists(mark); ++i) QTest::qWait(10);
        w.models()->setNetworkMode(NetworkMode::Offline);
        QTRY_VERIFY_WITH_TIMEOUT(ended.count() == 1, 90000);
        QVERIFY2(QFileInfo::exists(mark), qPrintable(page->runStateText()));
        QCOMPARE(page->lastCode(), QStringLiteral("net.offline"));
        QCOMPARE(page->cells()->rowCount(), 2);
        QCOMPARE(page->cells()->item(0, 3)->text(), QStringLiteral("uncertain"));
        QVERIFY2(page->cells()->item(0, 5)->text().contains(QStringLiteral("may be charged")), qPrintable(page->cells()->item(0, 5)->text()));
        QCOMPARE(page->cells()->item(1, 3)->text(), QStringLiteral("pending"));
        QCOMPARE(linesIn(count), 1);
        // Rerun, online again: the question comes first; No starts nothing.
        w.models()->setNetworkMode(NetworkMode::ApprovedRemote);
        int asked = 0;
        page->setRerunAsk([&](int cell) {
            asked += cell == 1 ? 1 : 0;
            return false;
        });
        page->cells()->selectRow(0);
        QVERIFY(!page->rerunSelected());
        QCOMPARE(asked, 1);
        QCOMPARE(page->lastCode(), QStringLiteral("factory.rerun_cancelled"));
        QCOMPARE(linesIn(count), 1);
    }
    // The reader's fault 1 (lead, 23 December): the whole answer has arrived and the program has not ended yet when Offline is
    // chosen. The program is ended, and the answer, already paid for, is the send's result.
    void factoryCompleteAnswerKeptOnOffline() {
        ai::factory::SendOutcome out;
        int starts = 0;
        factorySendThenOffline("success.jsonl", &out, &starts);
        if (QTest::currentTestFailed()) return;
        QVERIFY2(out.response.ok, out.response.failure.code.c_str());
        QCOMPARE(QString::fromStdString(out.response.text), completeText());
        QCOMPARE(QString::fromStdString(out.identity["cell"]["reply_kept"].asString()), QString("complete_after_offline"));
        QCOMPARE(starts, 1);
    }
    // The same moment from the other side: the program has ended by itself with its whole answer while the Offline check is
    // being read, and that check then says Offline. The answer stays the send's result.
    void factoryAnswerEndedWhileOfflineRead() {
        QTemporaryDir d;
        const QString mark = d.filePath("replayed.txt");
        FactoryCliRouteFacts f;
        f.program = stand_in(d.filePath("rec.json"), "slow:300");  // long enough for the check to be read while it runs
        f.program.extraEnv["FAKE_CLAUDE_REPLAYED"] = mark.toStdString();
        f.model = "claude-opus-5-5";
        f.timeoutMs = 60000;
        const auto sending = std::this_thread::get_id();
        std::atomic<int> readWhileRunning{0};
        f.offline = [&] {
            if (std::this_thread::get_id() == sending) return false;  // the checks before the start: online
            ++readWhileRunning;
            for (int i = 0; i < 2400 && !QFileInfo::exists(mark); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(25));
            std::this_thread::sleep_for(std::chrono::milliseconds(2000));  // the program has ended by now
            return true;
        };
        const auto attempt = std::filesystem::path(d.filePath("attempt").toStdString());
        std::filesystem::create_directories(attempt);
        const auto out = makeFactoryCliRoute(f)->makeSender()->send(factoryRequest(f.model), attempt);
        QVERIFY2(readWhileRunning.load() >= 1, "the Offline check was not read while the program ran");
        QVERIFY2(out.response.ok, out.response.failure.code.c_str());
        QCOMPARE(QString::fromStdString(out.response.text), completeText());
    }
    // Offline chosen after the send began and before the program starts: nothing starts and nothing may be charged.
    void factoryOfflineJustBeforeStart() {
        QTemporaryDir d;
        const QString starts = d.filePath("starts.txt");
        FactoryCliRouteFacts f;
        f.program = stand_in(d.filePath("rec.json"), "replay");
        f.program.extraEnv["FAKE_CLAUDE_COUNT"] = starts.toStdString();
        f.model = "claude-opus-5-5";
        f.timeoutMs = 60000;
        std::atomic<int> reads{0};
        f.offline = [&] { return ++reads > 1; };  // online at the first look, Offline from the second
        const auto attempt = std::filesystem::path(d.filePath("attempt").toStdString());
        std::filesystem::create_directories(attempt);
        const auto out = makeFactoryCliRoute(f)->makeSender()->send(factoryRequest(f.model), attempt);
        QVERIFY(!out.response.ok);
        QCOMPARE(QString::fromStdString(out.response.failure.code), QString("net.offline"));
        QVERIFY2(out.response.failure.message.find("may be charged") == std::string::npos, out.response.failure.message.c_str());
        QVERIFY(!out.reachedModel.value_or(false));
        QVERIFY2(!QFileInfo::exists(starts), "Claude Code was started after Offline was chosen");
    }
};

MG_QTEST_MAIN(test_offline_stops_claude_code, TestOfflineStopsClaudeCode)
#include "test_offline_stops_claude_code.moc"
