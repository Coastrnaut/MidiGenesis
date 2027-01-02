// MG-4116 (reader's faults 1 and 2): the studio's song factory asks the installed Claude Code which flags it knows before it
// uses it, on both pages, and a check belongs to the program file it was made with. Offscreen; the stand-in claude program
// only (never the real one); no key; no network.
// Cases:
//   bothPagesRefuseAMissingFlag   the Run page (Plan, Start) and the Ask view (before any plan, and at the run) refuse
//                                 cli.flags_missing and name the flag, when --help lacks it, fails or prints nothing
//   updatedProgramIsAskedAgain    the program file is replaced under the same path and its new --help lacks a flag: the Run
//                                 page, the Ask view, Send of an earlier preview and Prepare refuse; nothing starts
//   updatedVersionIsNotSentTo     the replaced file answers with another version: the Run page and Send of an earlier preview
//                                 refuse, a new Prepare shows the new version
//   unlistedEffortRefused         the studio's factory refuses an effort that --help does not confirm (the level or --effort not
//                                 listed, the help failing or empty) on both pages, and when a run takes its route
//   listedOrNoEffortPasses        no effort, or one that --help lists: both pages give a route, and nothing is sent by that
//   findKeepsTheWindowAlive       Find Claude Code waits for a slow program without holding the window still
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QScopeGuard>
#include <QLineEdit>
#include <QTemporaryDir>
#include <QtTest>

#include "ai_connection_wiring.h"
#include "claude_cli_test_util.h"
#include "cli_route_settings_panel.h"
#include "factory_ask_view.h"
#include "factory_panel.h"
#include "factory_run_page.h"
#include "mainwindow.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/factory_cli_route.h"
#include "midigenesis/qt/private_work_folder.h"

using namespace mg;
using namespace mg::qt;
using namespace mg::gui;
using namespace mg::test::cli;

namespace {

constexpr const char* kFlag = "--no-session-persistence";

class MemoryStore : public CredentialStore {
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return true; }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return "memory (test)"; }
};

// A studio window whose Claude Code route is chosen and connected to a copy of the stand-in (so the test can replace it).
struct Studio {
    QTemporaryDir d;
    std::unique_ptr<MainWindow> w;
    std::shared_ptr<CliStudioRoute> route;
    QString program() const { return d.filePath("claude-copy.exe"); }
    QString record() const { return d.filePath("rec.json"); }
    QString runDir() const { return d.filePath("run"); }
    // MG-4369: the stand-in's help, read from this file (FAKE_CLAUDE_HELP_FILE): --help runs with the child environment of
    // a send, so a variable of this process would not reach it.
    QString helpFile() const { return d.filePath("help-mode.txt"); }
    bool plantHelp(const QByteArray& mode) const {
        QFile f(helpFile());
        return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(mode) == mode.size();
    }

    bool open(const std::string& version = "0.0.0-fake", const std::string& effort = {}) {
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = d.filePath("factory-check.mgworkspace");
        o.credentialStore = std::make_shared<MemoryStore>();
        w = std::make_unique<MainWindow>(o);
        auto* wiring = w->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly);
        if (!wiring || !QFile::copy(fakeProgram(), program())) return false;
        QFile(program()).setPermissions(QFile(program()).permissions() | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        route = wiring->cliRoute();
        if (!route || !route->choose(true).ok()) return false;
        auto s = route->state().settings;
        s.model = "claude-opus-5-5";
        s.effort = effort;
        if (!route->setSettings(s).ok()) return false;
        CliProgram p;
        p.program = program();
        p.prefixArgs = {fakeName()};
        p.cliVersion = version;
        p.fake = true;
        p.environmentSource = cleanEnvironment;
        p.extraEnv = {{"FAKE_CLAUDE_RECORD", record().toStdString()}, {"FAKE_CLAUDE_FIXTURE", fixture("success.jsonl").toStdString()},
                      {"FAKE_CLAUDE_HELP_FILE", helpFile().toStdString()}};
        p.timeoutMs = p.idleTimeoutMs = 60000;
        route->setProgram(p);
        return true;
    }
    // Claude Code updates itself: other bytes under the same path. The new program's help follows helpFile().
    bool replaceProgram() const {
        QFile f(program());
        return f.open(QIODevice::Append) && f.write("updated") == 7;
    }
    FactoryRunPage* page() const { return w->findChild<FactoryRunPage*>(); }
    bool plan(const std::string& effort = {}) {
        auto* panel = w->findChild<FactoryPanel*>();
        if (!panel || !page()) return false;
        page()->setSynchronous(true);
        panel->setRunDir(runDir());
        auto put = [&](const char* name, const QByteArray& text) {
            QFile f(d.filePath(QString::fromLatin1(name)));
            return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(text) == text.size();
        };
        const std::string field = effort.empty() ? std::string() : "\"effort\":\"" + effort + "\",";
        if (!put("arm.json", QByteArray::fromStdString(R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5",)" + field +
                                                       R"("cli_version":")" + route->program()->cliVersion + "\"}")) ||
            !put("cells.json", R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"One","brief":"a fast funk song","seed":1}]})"))
            return false;
        page()->findChild<QLineEdit*>(QStringLiteral("factoryArmFile"))->setText(d.filePath("arm.json"));
        page()->findChild<QLineEdit*>(QStringLiteral("factoryPoolFile"))->setText(d.filePath("cells.json"));
        return page()->plan();
    }
    bool nothingSent() const {
        return !QFile::exists(record()) &&
               !QFile::exists(QString::fromStdString(ai::factory::attemptFolder(runDir().toStdString(), 1, 1).string()));
    }
    ai::factory::Arm arm(const std::string& effort = {}) const {
        ai::factory::Arm a;
        a.route = "cli";
        a.model = "claude-opus-5-5";
        a.cliVersion = route->program()->cliVersion;
        a.effort = effort;
        return a;
    }
};

ai::UsageReading reading() { return ai::UsageReading{40, 30, QDateTime::currentSecsSinceEpoch(), "entered"}; }

}  // namespace

class TestFactoryClaudeCheck : public QObject {
    Q_OBJECT
private slots:
    void bothPagesRefuseAMissingFlag_data() {
        QTest::addColumn<QByteArray>("help");
        QTest::newRow("flag not listed") << QByteArray("no_flag:--no-session-persistence");
        QTest::newRow("help fails") << QByteArray("fail");
        QTest::newRow("help prints nothing") << QByteArray("empty");
    }
    void bothPagesRefuseAMissingFlag() {
        QFETCH(QByteArray, help);
        Studio s;
        QVERIFY(s.open());
        QVERIFY(s.plantHelp(help));
        // The Run page, as the person uses it: Plan, then Start. The plan is not approved: the refusal comes before that question.
        QVERIFY2(s.plan(), qPrintable(s.page()->runStateText()));
        QVERIFY(!s.page()->start());
        QCOMPARE(s.page()->lastCode(), QStringLiteral("cli.flags_missing"));
        // The Ask view: before any plan is made or shown, and again when a run takes its route.
        auto env = FactoryAskView::envFor(s.w.get());
        QVERIFY(env && env->arm && env->resolve);
        const auto arm = env->arm();
        QVERIFY(!arm.ok());
        QCOMPARE(QString::fromStdString(arm.error().code), QString("cli.flags_missing"));
        QVERIFY2(QString::fromStdString(arm.error().message).contains(kFlag), arm.error().message.c_str());
        const auto route = env->resolve(s.arm(), std::filesystem::path(s.runDir().toStdString()));
        QVERIFY(!route.ok());
        QCOMPARE(QString::fromStdString(route.error().code), QString("cli.flags_missing"));
        QVERIFY(s.nothingSent());
    }
    void updatedProgramIsAskedAgain() {
        Studio s;
        QVERIFY(s.open());
        QVERIFY(s.route->recordConsent("proj-1").ok());
        auto early = s.route->prepare("proj-1", s.d.filePath("project"), "ask", std::string(), "make the chorus brighter", mg::ai::SongContent::noSong());
        QVERIFY2(early.ok(), early.ok() ? "" : early.error().message.c_str());  // the program of today knows every flag
        QVERIFY2(s.plan(), qPrintable(s.page()->runStateText()));
        auto env = FactoryAskView::envFor(s.w.get());
        QVERIFY(env && env->arm().ok());

        QVERIFY(s.replaceProgram());
        QVERIFY(s.plantHelp(QByteArray("no_flag:") + kFlag));
        const auto out = s.route->send(early.value(), reading());
        QCOMPARE(QString::fromStdString(out.decision.code), QString("cli.flags_missing"));
        QVERIFY2(QString::fromStdString(out.decision.message).contains(kFlag), out.decision.message.c_str());
        QVERIFY(!out.started);
        QVERIFY(!s.page()->start());
        QCOMPARE(s.page()->lastCode(), QStringLiteral("cli.flags_missing"));
        const auto arm = env->arm();
        QVERIFY(!arm.ok());
        QCOMPARE(QString::fromStdString(arm.error().code), QString("cli.flags_missing"));
        QVERIFY(!s.route->prepare("proj-1", s.d.filePath("project"), "ask", std::string(), "make the chorus brighter", mg::ai::SongContent::noSong()).ok());
        QVERIFY(s.nothingSent());
    }
    void updatedVersionIsNotSentTo() {
        Studio s;
        QVERIFY(s.open("2.1.1"));  // the version of the file as it was; the replaced file answers 0.0.0-fake
        QVERIFY(s.route->recordConsent("proj-1").ok());
        auto early = s.route->prepare("proj-1", s.d.filePath("project"), "ask", std::string(), "make the chorus brighter", mg::ai::SongContent::noSong());
        QVERIFY2(early.ok(), early.ok() ? "" : early.error().message.c_str());
        QCOMPARE(QString::fromStdString(early.value().cliVersion), QString("2.1.1"));
        QVERIFY2(s.plan(), qPrintable(s.page()->runStateText()));

        QVERIFY(s.replaceProgram());
        QVERIFY(!s.page()->start());
        QCOMPARE(s.page()->lastCode(), QStringLiteral("factory.cli_version"));
        const auto out = s.route->send(early.value(), reading());
        QCOMPARE(QString::fromStdString(out.decision.code), QString("cli.version_changed"));
        QVERIFY(!out.started);
        auto next = s.route->prepare("proj-1", s.d.filePath("project"), "ask", std::string(), "make the chorus brighter", mg::ai::SongContent::noSong());
        QVERIFY2(next.ok(), next.ok() ? "" : next.error().message.c_str());
        QCOMPARE(QString::fromStdString(next.value().cliVersion), QString("0.0.0-fake"));
        QVERIFY(!s.route->hasConsent("proj-1"));  // consent is per version: the person is asked again
        QVERIFY(s.nothingSent());
    }
    void unlistedEffortRefused_data() {
        QTest::addColumn<QByteArray>("help");
        QTest::newRow("level not listed") << QByteArray("no_level");
        QTest::newRow("no --effort flag") << QByteArray("no_effort");
        QTest::newRow("help fails") << QByteArray("fail");  // these two also miss every flag: the effort's code comes first
        QTest::newRow("help prints nothing") << QByteArray("empty");
    }
    void unlistedEffortRefused() {
        QFETCH(QByteArray, help);
        Studio s;
        QVERIFY(s.open("0.0.0-fake", "max"));
        QVERIFY(s.plantHelp(help));
        QVERIFY2(s.plan("max"), qPrintable(s.page()->runStateText()));
        QVERIFY(!s.page()->start());
        QCOMPARE(s.page()->lastCode(), QStringLiteral("factory.cli_effort_unavailable"));
        auto env = FactoryAskView::envFor(s.w.get());
        QVERIFY(env && env->arm && env->resolve);
        const auto arm = env->arm();
        QVERIFY(!arm.ok());
        QCOMPARE(QString::fromStdString(arm.error().code), QString("factory.cli_effort_unavailable"));
        const auto route = env->resolve(s.arm("max"), std::filesystem::path(s.runDir().toStdString()));
        QVERIFY(!route.ok());
        QCOMPARE(QString::fromStdString(route.error().code), QString("factory.cli_effort_unavailable"));
        // Both pages say what the command line says: the words of the one shared check for the same program.
        CliProgram program = *s.route->program();
        const auto shared = factoryProgramRefusal(program, program.cliVersion, "max");
        QVERIFY(shared && !shared->message.empty());
        const QString words = QString::fromStdString(shared->message);
        QCOMPARE(s.page()->runStateText(), QStringLiteral("factory.cli_effort_unavailable: ") + words);
        QCOMPARE(QString::fromStdString(arm.error().message), words);
        QCOMPARE(QString::fromStdString(route.error().message), words);
        QVERIFY(s.nothingSent());
    }
    void listedOrNoEffortPasses_data() {
        QTest::addColumn<std::string>("effort");
        QTest::newRow("no effort named") << std::string();
        QTest::newRow("a listed level") << std::string("max");
    }
    void listedOrNoEffortPasses() {
        QFETCH(std::string, effort);
        Studio s;
        QVERIFY(s.open("0.0.0-fake", effort));  // the stand-in's full help
        QVERIFY(s.page());
        const std::filesystem::path folder(s.runDir().toStdString());
        const auto run = s.page()->routeResolver()(s.arm(effort), folder);  // the Run page's route, as Start takes it
        QVERIFY2(run.ok(), run.ok() ? "" : run.error().message.c_str());
        QVERIFY(run.value() && run.value()->name() == "cli");
        auto env = FactoryAskView::envFor(s.w.get());
        QVERIFY(env && env->arm && env->resolve);
        const auto arm = env->arm();
        QVERIFY2(arm.ok(), arm.ok() ? "" : arm.error().message.c_str());
        QCOMPARE(QString::fromStdString(arm.value().effort), QString::fromStdString(effort));
        const auto ask = env->resolve(arm.value(), folder);
        QVERIFY2(ask.ok(), ask.ok() ? "" : ask.error().message.c_str());
        QVERIFY(ask.value() && ask.value()->name() == "cli");
        QVERIFY(s.nothingSent());
    }
    // MG-4816: Find Claude Code with the studio's own search: no private folder, so the panel names the reason and the program
    // (a planted script that would write a file) is not started. Planted fault: 4816-panel-says-not-found.
    void findNamesTheMissingFolder() {
        const QByteArray before = qgetenv("MG_NO_LIVE_CALLS");
        qunsetenv("MG_NO_LIVE_CALLS");  // the planted script only; never the real program
        const auto again = qScopeGuard([before] {
            PrivateWorkFolder::setCommonPlaceForTest({});
            if (!before.isEmpty()) qputenv("MG_NO_LIVE_CALLS", before);
        });
        QTemporaryDir d;
        const QString place = QFileInfo(d.path()).canonicalFilePath() + "/common", program = d.filePath("claude-planted.cmd");
        QVERIFY(QDir().mkpath(place + "/.claude"));
        QFile f(program);
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write("@echo started> \"%~dp0started.txt\"\r\n") > 0);
        f.close();
        PrivateWorkFolder::setCommonPlaceForTest(place);
        auto route = std::make_shared<CliStudioRoute>(d.filePath("cli-route.json"), d.filePath("data"));
        QVERIFY(route->load().ok());
        CliRouteSettingsPanel panel(route);
        panel.findChild<QLineEdit*>("cliRouteProgram")->setText(program);
        const QString said = panel.findProgram();
        QVERIFY2(said.startsWith("Claude Code was found but not started: ") && said.contains(".claude"), qPrintable(said));
        QVERIFY(!QFileInfo::exists(d.filePath("started.txt")) && !route->program());
    }
    void findKeepsTheWindowAlive() {
        QTemporaryDir d;
        auto route = std::make_shared<CliStudioRoute>(d.filePath("cli-route.json"), d.filePath("data"));
        QVERIFY(route->load().ok());
        CliRouteSettingsPanel panel(route, [](const QString&) -> std::optional<CliProgram> {
            QThread::msleep(600);  // a program that is slow to answer --version or --help
            return std::nullopt;
        });
        int ticks = 0;
        QTimer timer;
        connect(&timer, &QTimer::timeout, this, [&ticks] { ++ticks; });
        timer.start(20);
        const QString said = panel.findProgram();
        QVERIFY2(ticks >= 5, qPrintable(QString::number(ticks)));  // the window went on working while it waited
        QCOMPARE(said, QString::fromUtf8(kCliNotConnectedText));
    }
};

MG_QTEST_MAIN(test_factory_claude_check, TestFactoryClaudeCheck)
#include "test_factory_claude_check.moc"
