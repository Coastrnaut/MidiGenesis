// MG-3665 T008: "ask for N songs" in the studio, offscreen. The Claude Code rows start the fake claude only (never the
// real program); the shell rows use the scripted mock route. Synthetic data only; nothing reaches a model.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QProcessEnvironment>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <fstream>
#include <memory>
#include <sstream>

#include "ai_connection_wiring.h"
#include "ai_new_song_window.h"
#include "ai_verb_transport.h"
#include "factory_ask_view.h"
#include "mainwindow.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/qt/factory_cli_route.h"
#include "simple_compose_page.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
namespace fac = mg::ai::factory;

namespace {
constexpr const char* kFakeVersion = "0.0.0-fake (Claude Code)";

std::int64_t nowS() { return QDateTime::currentSecsSinceEpoch(); }

// The first attempt record of a run (shown when a row fails).
QString firstRecord(const QString& run) {
    QDir cells(run + "/cells");
    for (const QString& c : cells.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
        QFile f(cells.filePath(c) + "/attempt-1/record.json");
        if (f.open(QIODevice::ReadOnly)) return QString::fromUtf8(f.readAll()).left(1500);
    }
    return QStringLiteral("(no record)");
}

// A file's bytes as UTF-8 text ("" when it cannot be read).
std::string readAll(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll().toStdString() : std::string();
}

int attemptCount(const QString& run) {
    int n = 0;
    QDir cells(run + "/cells");
    for (const QString& c : cells.entryList(QDir::Dirs | QDir::NoDotAndDotDot))
        n += static_cast<int>(QDir(cells.filePath(c)).entryList({QStringLiteral("attempt-*")}, QDir::Dirs).size());
    return n;
}

// The fake Claude Code route; `weekly` is the planted weekly usage percent of every reading.
FactoryAskView::Env fakeEnv(const QString& runs, double weekly = 10.0, bool fiveHourReported = true) {
    FactoryAskView::Env env;
    env.runsFolder = runs;
    env.arm = []() -> Result<fac::Arm> {
        Json j(JsonObject{{"schema", Json(fac::kArmSchema)}, {"route", Json("cli")}, {"model", Json("claude-opus-5-5")},
                          {"cli_version", Json(kFakeVersion)}});
        return fac::parseArm(j, std::filesystem::path());
    };
    env.resolve = [](const fac::Arm& arm, const std::filesystem::path&) -> Result<std::unique_ptr<fac::Route>> {
        qt::FactoryCliRouteFacts f;
        f.program.program = QStringLiteral(MG_FAKE_CLAUDE);
        f.program.prefixArgs = {QStringLiteral(MG_FAKE_CLAUDE_PROGRAM)};
        f.program.fake = true;
        f.program.cliVersion = kFakeVersion;
        // The send guard refuses to start while an API-key variable is set; the developer's shell may carry one.
        f.program.environmentSource = [] {
            mg::ai::EnvMap env;
            const QProcessEnvironment sys = QProcessEnvironment::systemEnvironment();
            for (const QString& k : sys.keys())
                if (!k.startsWith(QLatin1String("ANTHROPIC_")) && !k.startsWith(QLatin1String("CLAUDE_CODE_")) &&
                    k != QLatin1String("AWS_BEARER_TOKEN_BEDROCK"))
                    env[k.toStdString()] = sys.value(k).toStdString();
            return env;
        };
        f.program.extraEnv["FAKE_CLAUDE_FIXTURE"] = std::string(MG_CLAUDE_CLI_FIXTURES) + "/factory_two_turns.jsonl";
        f.model = arm.model;
        f.maxTokens = arm.maxTokens;
        f.timeoutMs = 60000;
        return Result<std::unique_ptr<fac::Route>>(qt::makeFactoryCliRoute(std::move(f)));
    };
    // A clock that moves one second per look, so each planted reading is newer than the send before it (a reading is
    // never valid at or before the last send start, and the runner counts whole seconds).
    auto tick = std::make_shared<std::atomic<std::int64_t>>(nowS());
    env.clock = [tick] { return tick->fetch_add(1); };
    env.usage = [weekly, tick, fiveHourReported]() -> std::optional<mg::ai::UsageReading> {
        mg::ai::UsageReading r;
        r.fiveHourPercent = fiveHourReported ? 5 : 0;  // MG-3770: a weekly-only reading has no five-hour figure
        r.fiveHourReported = fiveHourReported;
        r.weeklyPercent = weekly;
        r.readAt = tick->fetch_add(1);
        r.source = "planted";
        return r;
    };
    env.author = QStringLiteral("tester");
    return env;
}

mg::ai::BatchRequest ask(const char* sentence) {
    auto r = mg::ai::parseBatchRequest(sentence);
    if (!r.ok() || !r.value()) qFatal("not a batch: %s", sentence);
    return *r.value();
}

std::string fixtureText(const std::string& rel) {
    std::ifstream f(std::string(MG_FIXTURE_DIR) + "/ai_verbs/" + rel, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    return o;
}

class CountingStub : public VerbTransport {
public:
    QString label() const override { return QStringLiteral("stub"); }
    bool isMock() const override { return true; }
    VerbSendResult send(const ai::verbs::VerbRequest&) override {
        ++sends;
        return {};
    }
    void cancel() override {}
    std::atomic<int> sends{0};
};
}  // namespace

class TestFactoryAsk : public QObject {
    Q_OBJECT
private slots:
    void planPilotRelease();
    void threeSongsNoRelease();
    void weeklyStopSendsNothing();
    void weekly99Sends();
    void weeklyOnlyReadingNotReported();
    void closeBeforeApproveSendsNothing();
    void shellRoutesBatchAndOpensSong();
    void effortRefusedInBothViews();
};

// "make 12 funk songs ..." -> plan 12 / pilot 4 with 0 sends; Approve -> 4 sends, waiting; nothing -> 0 more;
// Release -> the other 8.
void TestFactoryAsk::planPilotRelease() {
    QTemporaryDir d;
    FactoryAskView v(fakeEnv(d.filePath("runs")));
    QVERIFY(v.plan(ask("make 12 funk songs with a long intro")));
    QVERIFY(v.planText().contains("Songs: 12 (funk)"));
    QVERIFY(v.planText().contains("Pilot: 4 songs first; the other 8 wait for Release"));
    QVERIFY(v.planText().contains("Guard: pauses at"));
    QVERIFY(!v.approveButton()->isDefault() && !v.approveButton()->autoDefault());
    QVERIFY(!v.approveButton()->accessibleName().isEmpty() && !v.releaseButton()->accessibleName().isEmpty());
    QCOMPARE(attemptCount(v.runDir()), 0);
    QVERIFY(!QFile::exists(v.runDir() + "/consent.json"));
    QFile cells(v.runDir() + "/cells.json");
    QVERIFY(cells.open(QIODevice::ReadOnly));
    QCOMPARE(QString::fromUtf8(cells.readAll()).count("The person also said: with a long intro"), 12);
    QCOMPARE(v.songList()->count(), 12);

    QVERIFY(v.approve());
    QVERIFY(v.waitIdle(120000));
    QVERIFY2(v.runState() == "waiting_for_release", qPrintable(v.statusText()));
    int replied = 0;  // FR-006: the list shows each pilot song's outcome
    for (int i = 0; i < v.songList()->count(); ++i) replied += v.songList()->item(i)->text().contains("replied") ? 1 : 0;
    QCOMPARE(replied, 4);
    QCOMPARE(v.sendsTotal(), 4);
    QCOMPARE(attemptCount(v.runDir()), 4);
    QVERIFY(v.releaseButton()->isEnabled());
    QVERIFY(!v.approve());  // one approval
    QCOMPARE(attemptCount(v.runDir()), 4);
    QVERIFY(QFile::exists(v.runDir() + "/usage.json"));  // the reading before the sends, kept with the run

    QVERIFY(v.release());
    QVERIFY(v.waitIdle(120000));
    QVERIFY2(v.runState() == "done", qPrintable(v.statusText() + "\n" + firstRecord(v.runDir())));
    QCOMPARE(v.sendsTotal(), 12);
    QCOMPARE(attemptCount(v.runDir()), 12);
}

void TestFactoryAsk::threeSongsNoRelease() {
    QTemporaryDir d;
    FactoryAskView v(fakeEnv(d.filePath("runs")));
    QVERIFY(v.plan(ask("make 3 funk songs")));
    QVERIFY(v.planText().contains("Pilot: all 3 songs (no Release step)"));
    QVERIFY(v.approve());
    QVERIFY(v.waitIdle(120000));
    QVERIFY2(v.runState() == "done", qPrintable(v.statusText() + "\n" + firstRecord(v.runDir())));
    QCOMPARE(v.sendsTotal(), 3);
    QVERIFY(!v.releaseButton()->isEnabled());
    // MG-3770 AC-2: a reading with a session figure is written as before (no five_hour_reported field).
    const Json u = Json::parse(readAll(v.runDir() + "/usage.json")).value();
    QCOMPARE(u["five_hour_percent"].asDouble(-1), 5.0);
    QVERIFY(!u.contains("five_hour_reported"));
}

// MG-3770 AC-1: a weekly-only reading is kept as five-hour not reported, never as 0%.
void TestFactoryAsk::weeklyOnlyReadingNotReported() {
    QTemporaryDir d;
    FactoryAskView v(fakeEnv(d.filePath("runs"), 10.0, false));
    QVERIFY(v.plan(ask("make 3 funk songs")));
    QVERIFY(v.approve());
    QVERIFY(v.waitIdle(120000));
    QVERIFY2(v.runState() == "done", qPrintable(v.statusText() + "\n" + firstRecord(v.runDir())));
    QCOMPARE(v.sendsTotal(), 3);
    const Json u = Json::parse(readAll(v.runDir() + "/usage.json")).value();
    QVERIFY(u["five_hour_percent"].isNull());
    QVERIFY(u["five_hour_reported"].isBool() && !u["five_hour_reported"].asBool(true));
    QCOMPARE(u["weekly_percent"].asDouble(), 10.0);
}

// A planted weekly reading of 100% stops the run before any send (the MG-3662 guard holds in the batch; MG-3907 moved the
// stop from 79% to 100%).
void TestFactoryAsk::weeklyStopSendsNothing() {
    QTemporaryDir d;
    FactoryAskView v(fakeEnv(d.filePath("runs"), 100.0));
    QVERIFY(v.plan(ask("make 6 funk songs")));
    QVERIFY(v.approve());
    QVERIFY(v.waitIdle(120000));
    QVERIFY2(v.runState() != "done" && v.runState() != "waiting_for_release", qPrintable(v.statusText()));
    QCOMPARE(v.runCode(), QStringLiteral("cli.usage.weekly_stop"));
    QCOMPARE(v.sendsTotal(), 0);
    QCOMPARE(attemptCount(v.runDir()), 0);
}

// MG-3907: a planted weekly reading of 99% no longer stops the batch; every song is sent; the plan names the 100% stop.
void TestFactoryAsk::weekly99Sends() {
    QTemporaryDir d;
    FactoryAskView v(fakeEnv(d.filePath("runs"), 99.0));
    QVERIFY(v.plan(ask("make 3 funk songs")));
    QVERIFY2(v.planText().contains("stops at 100% of the week"), qPrintable(v.planText()));
    QVERIFY(v.approve());
    QVERIFY(v.waitIdle(120000));
    QVERIFY2(v.runState() == "done", qPrintable(v.statusText() + "\n" + firstRecord(v.runDir())));
    QCOMPARE(v.sendsTotal(), 3);
}

void TestFactoryAsk::closeBeforeApproveSendsNothing() {
    QTemporaryDir d;
    QString run;
    {
        FactoryAskView v(fakeEnv(d.filePath("runs")));
        v.show();
        QVERIFY(v.plan(ask("make 12 funk songs")));
        run = v.runDir();
        v.findChild<QPushButton*>(QStringLiteral("factoryAskClose"))->click();
        QVERIFY(!v.isVisible());
    }
    QCOMPARE(attemptCount(run), 0);
    QVERIFY(!QFile::exists(run + "/consent.json"));
    QVERIFY(QFile::exists(run + "/run.json"));  // the plan stays, unsent
}

// The simple page: a batch sentence with an AI chosen opens the view (the verb backend sends nothing); any other
// sentence keeps MG-3660's new-song window. A delivered song opens as a new song.
// MG-3926: the ask view's resolver and the Run page's resolver refuse an arm effort the connected Claude Code does not
// list, with the factory's code and wording (qt::factoryEffortRefusal), before any route or send exists; a listed level
// and an arm without effort resolve as before. The program is a planted CliProgram (nothing is started).
void TestFactoryAsk::effortRefusedInBothViews() {
    QTemporaryDir d;
    FactoryAskView::setEnvSource({});
    setVerbRoute("api", VerbRoute{});
    VerbRoute cli;
    cli.chosen = [] { return true; };
    setVerbRoute("cli", cli);
    MainWindow w(opts(d));
    auto* wiring = w.findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly);
    QVERIFY(wiring && wiring->cliRoute());
    auto route = wiring->cliRoute();
    QVERIFY(route->choose(true).ok());
    const auto armWith = [](const char* effort) {
        Json j(JsonObject{{"schema", Json(fac::kArmSchema)}, {"route", Json("cli")}, {"model", Json("claude-opus-5-5")},
                          {"cli_version", Json(kFakeVersion)}});
        if (*effort) j["effort"] = Json(effort);
        auto a = fac::parseArm(j, std::filesystem::path());
        if (!a.ok()) qFatal("arm: %s", a.error().message.c_str());
        return a.value();
    };
    struct Case {
        bool helpRead, flag;
        std::vector<std::string> levels;
        const char* effort;
        const char* reason;  // "" = resolves
    } cases[] = {{true, true, {"low", "medium", "high", "xhigh", "max"}, "max", ""},
                 {true, false, {}, "high", "does not list --effort"},
                 {true, true, {"low", "medium", "high"}, "xhigh", "does not list that level"},
                 {false, false, {}, "high", "could not be read"},
                 {false, false, {}, "", ""}};
    for (const auto& c : cases) {
        qt::CliProgram p;
        p.program = QStringLiteral(MG_FAKE_CLAUDE);
        p.fake = true;
        p.cliVersion = kFakeVersion;
        p.helpRead = c.helpRead;
        p.support.effort = c.flag;
        p.support.effortLevels = c.levels;
        route->setProgram(p);
        const fac::Arm arm = armWith(c.effort);
        const auto env = FactoryAskView::envFor(&w);
        QVERIFY(env && env->resolve);
        const auto viaAsk = env->resolve(arm, std::filesystem::path(d.path().toStdString()));
        const auto viaRunPage = factoryPanelRoutes(&w)(arm, std::filesystem::path(d.path().toStdString()));
        const auto expected = qt::factoryEffortRefusal(p, arm.effort);
        for (const auto* r : {&viaAsk, &viaRunPage}) {
            if (!*c.reason) {
                QVERIFY2(r->ok(), r->ok() ? "" : r->error().message.c_str());
                QVERIFY(!expected);
            } else {
                QVERIFY(!r->ok());
                QCOMPARE(QString::fromStdString(r->error().code), QString("factory.cli_effort_unavailable"));
                QVERIFY(QString::fromStdString(r->error().message).contains(c.reason));
                QVERIFY(QString::fromStdString(r->error().message).contains("nothing was sent"));
                QVERIFY(expected && expected->message == r->error().message);  // one shared function, one wording
            }
        }
    }
    QCOMPARE(attemptCount(d.filePath("factory-runs")), 0);
    setVerbRoute("cli", VerbRoute{});
}

void TestFactoryAsk::shellRoutesBatchAndOpensSong() {
    QTemporaryDir d, songs;
    QFile mock(d.filePath("mock.json"));
    QVERIFY(mock.open(QIODevice::WriteOnly));
    mock.write(Json(JsonObject{{"schema", Json("mg.factory.mock/1")}, {"default", Json(JsonObject{{"text", Json(fixtureText("replies/create_valid.txt"))}})}})
                   .dump()
                   .c_str());
    mock.close();
    const QString runs = d.filePath("runs"), base = d.path();
    FactoryAskView::setEnvSource([runs, base](QWidget*) -> std::optional<FactoryAskView::Env> {
        FactoryAskView::Env env;
        env.runsFolder = runs;
        env.arm = [base]() -> Result<fac::Arm> {
            Json j(JsonObject{{"schema", Json(fac::kArmSchema)}, {"route", Json("mock")}, {"model", Json("mock")}, {"mock", Json("mock.json")}});
            return fac::parseArm(j, pathFromUtf8(base.toStdString()));
        };
        env.resolve = [](const fac::Arm& arm, const std::filesystem::path&) { return fac::makeMockRoute(arm); };
        return env;
    });
    MainWindow w(opts(d));
    w.studioShell()->setNewSongFolder(songs.path());
    auto stub = std::make_shared<CountingStub>();
    VerbRoute route;
    route.chosen = [] { return true; };
    route.transport = [stub] { return std::static_pointer_cast<VerbTransport>(stub); };
    setVerbRoute("api", route);
    SimpleComposePage* p = w.studioShell()->composePage();
    p->promptEdit()->setPlainText(QStringLiteral("make 5 funk songs"));
    QVERIFY(p->create());
    FactoryAskView* v = w.studioShell()->factoryAskView();
    QVERIFY(v && v->isVisible());
    QVERIFY(v->planText().contains("Songs: 5 (funk)"));
    QVERIFY(!w.studioShell()->newSongWindow());
    QCOMPARE(stub->sends.load(), 0);
    QVERIFY(v->approve());
    QVERIFY(v->waitIdle(60000));
    QVERIFY2(v->runState() == "waiting_for_release", qPrintable(v->statusText()));
    QVERIFY2(v->openDelivered(1), qPrintable(v->statusText()));
    QTRY_VERIFY(w.document()->workspaceService() != nullptr);
    QCOMPARE(QDir(songs.path()).entryList(QDir::Dirs | QDir::NoDotAndDotDot).size(), 1);
    // A sentence that is not a batch keeps MG-3660's routing (here a song is open: the AI verbs panel).
    p->promptEdit()->setPlainText(QStringLiteral("a funk song at 104 BPM"));
    (void)p->create();
    QCOMPARE(w.studioShell()->factoryAskView(), v);
    QCOMPARE(stub->sends.load(), 0);
    clearVerbRoute("api");
    FactoryAskView::setEnvSource({});
}

MG_QTEST_MAIN(test_factory_ask, TestFactoryAsk)
#include "test_factory_ask.moc"
