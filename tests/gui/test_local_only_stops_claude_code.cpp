// MG-4279: with "Local only" chosen in the Models panel every Claude Code route of the studio is refused by name
// (net.local_only) before anything starts, as other remote providers are; a running one stops by the rules of MG-4227.
// Offscreen; the stand-in claude program only (never the real one); no key; no network.
// Cases:
//   refusalLeadsToSetting        each place that shows the refusal has a button that opens the network mode list (Models panel, or
//                                Settings > AI once the panel was moved there); the button changes no mode
//   refusesEveryRoute            compose, the verbs, the Ask view's plan and route, the usage reading, Find Claude Code: the
//                                message names "Local only" and the way out; 0 starts; Offline keeps its own name
//   sendOfEarlierPreviewRefused  a preview made under Approved remote: Send asks no consent and starts nothing
//   runPageRefused               Start on the Song factory Run page: no song is touched, 0 starts
//   askStepPaused                an approved plan pauses with no song touched; Resume under Approved remote makes the songs
//   laterSongRefused             a factory route made earlier (Ask view, Run page): its next send is refused, 0 starts
//   localOnlyJustBeforeStart     stored between Send and the start of the program: nothing starts, nothing counts
//   turnedOffSongNamed           Claude Code turned off while its song runs: the question about a model on this computer says that the
//                                song ends and may be charged, before the person agrees; then it ends
//   runningSendStopped, runningCompleteAnswerKept, runningSongStopped, runningUsageReadingStopped
//                                stored by this window or by another one while Claude Code runs
//   othersWorkAsBefore           nothing stored, and Approved remote: Claude Code works
#include "mg_test_main.h"
#include <QComboBox>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <filesystem>
#include <functional>
#include <thread>

#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "ai_song_flow.h"
#include "ai_verb_panel.h"
#include "claude_cli_test_util.h"
#include "cli_route_settings_panel.h"
#include "cli_send_preview.h"
#include "cli_verb_transport.h"
#include "factory_ask_view.h"
#include "factory_panel.h"
#include "factory_run_page.h"
#include "mainwindow.h"
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/ai/factory_ask.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/verbs.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/qt/local_detect.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "panels.h"
#include "settings_window.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::qt;
using namespace mg::gui;
using namespace mg::test::cli;

namespace {

const char* const kModel = "claude-opus-5-5";
const char* const kCode = "net.local_only";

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
    o.workspaceDir = d.filePath("local-only.mgworkspace");
    o.credentialStore = std::make_shared<MemoryStore>();
    return o;
}
// The mode as another window stores it: this window is not told.
void storeMode(QTemporaryDir& d, NetworkMode m) {
    QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
    NetworkSettings n = loadNetworkSettings(s);
    n.mode = m;
    saveNetworkSettings(s, n);
    s.sync();
}
int linesIn(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? static_cast<int>(f.readAll().count('\n')) : 0;
}
ai::UsageReading reading() { return ai::UsageReading{40, 30, QDateTime::currentSecsSinceEpoch(), "entered"}; }
QString completeText() {
    ai::CliExpectations e;
    e.model = kModel;
    return QString::fromStdString(ai::parseCliStream(readAll(fixture("success.jsonl")).toStdString(), e, true).response.text);
}
ai::StructuredRequest songRequest() {
    ai::StructuredRequest req;
    req.content = ai::SongContent::noSong();  // MG-4303: a request that says nothing about the song is refused
    req.model = kModel;
    req.system = "factory system text";
    req.turns = {{"user", "make the chorus brighter", {}, {}}};
    return req;
}

// A studio window whose Claude Code route is chosen and connected to the stand-in. Every start of the stand-in (a usage
// reading too) adds a line to starts.txt; `mark` appears once it has written everything it writes.
struct Studio {
    QTemporaryDir d;
    std::unique_ptr<MainWindow> w;
    std::shared_ptr<CliStudioRoute> route;
    QString count, mark;

    // An unset mode stores nothing.
    bool open(std::optional<NetworkMode> stored, const char* mode = "replay", const char* stream = "success.jsonl") {
        if (stored) storeMode(d, *stored);
        w = std::make_unique<MainWindow>(opts(d));
        auto* wiring = w->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly);
        route = wiring ? wiring->cliRoute() : nullptr;
        if (!route || !route->choose(true).ok()) return false;
        auto s = route->state().settings;
        s.model = kModel;
        if (!route->setSettings(s).ok() || !QDir().mkpath(d.filePath("share"))) return false;
        route->setUsageShareFolder(d.filePath("share"));
        count = d.filePath("starts.txt");
        mark = d.filePath("replayed.txt");
        CliProgram p;
        p.program = fakeProgram();
        p.prefixArgs = {fakeName()};
        p.cliVersion = "0.0.0-fake (Claude Code fake)";
        p.fake = true;
        p.environmentSource = cleanEnvironment;
        p.extraEnv = {{"FAKE_CLAUDE_MODE", mode},
                      {"FAKE_CLAUDE_FIXTURE", fixture(stream).toStdString()},
                      {"FAKE_CLAUDE_USAGE_FIXTURE", fixture("usage_ok.txt").toStdString()},
                      {"FAKE_CLAUDE_COUNT", count.toStdString()},
                      {"FAKE_CLAUDE_REPLAYED", mark.toStdString()}};
        p.timeoutMs = 60000;
        p.idleTimeoutMs = 60000;
        route->setProgram(p);
        return route->program().has_value();
    }
    void choose(NetworkMode m) { w->models()->setNetworkMode(m); }  // the person, in this window
    int starts() const { return linesIn(count); }
    Result<CliSendPreview> prepare() const {
        return route->prepare("proj-1", d.filePath("project"), "ask", std::string(), "make the chorus brighter", mg::ai::SongContent::noSong());
    }
    ai::factory::Arm arm() const {
        ai::factory::Arm a;
        a.route = "cli";
        a.model = kModel;
        a.cliVersion = route->program()->cliVersion;
        a.wallLimitS = 20;
        return a;
    }
    std::filesystem::path folder(const char* name) const {
        const auto p = std::filesystem::path(d.filePath(QString::fromLatin1(name)).toStdString());
        std::filesystem::create_directories(p);
        return p;
    }
};

// "" when code and message are the refusal the person must read; otherwise what is wrong.
QString wrongRefusal(const std::string& code, const std::string& message) {
    const QString all = QString::fromStdString(code + ": " + message);
    if (code != kCode) return "wrong code: " + all;
    if (!all.contains(QStringLiteral("Local only"))) return "the mode is not named: " + all;
    if (!all.contains(QStringLiteral("nothing was sent"))) return "it does not say that nothing was sent: " + all;
    if (!all.contains(QStringLiteral("Approved remote in Models > Network mode"))) return "the way out is missing: " + all;
    if (all.contains(QStringLiteral("networking is off"))) return "it says that networking is off: " + all;
    return {};
}
QString wrongStop(const std::string& code, const std::string& message) {
    const QString all = QString::fromStdString(code + ": " + message);
    if (code != kCode) return "wrong code: " + all;
    if (!all.contains(QStringLiteral("Local only"))) return "the mode is not named: " + all;
    if (!all.contains(QStringLiteral("may be charged"))) return "it does not say that it may be charged: " + all;
    return {};
}

}  // namespace

class TestLocalOnlyStopsClaudeCode : public QObject {
    Q_OBJECT
    const ConsentGiven consentGiven_;  // MG-4672: for the readings on the test's own thread
private:
    // Runs `work` on its own thread, stores "Local only" once `ready` says so and waits for the end. `tookMs`: from the
    // choice to the end. `giveUp` ends the work when it did not stop (so a failing check leaves no program behind).
    static void whileRunning(Studio& s, bool otherWindow, const std::function<bool()>& ready, const std::function<void()>& work,
                             const std::function<void()>& giveUp, qint64* tookMs, bool* wasReady) {
        std::atomic<bool> done{false};
        std::thread t([&] {
            work();
            done = true;
        });
        for (int i = 0; i < 2000 && !ready(); ++i) QTest::qWait(10);
        *wasReady = ready();
        QElapsedTimer clock;
        clock.start();
        if (otherWindow) storeMode(s.d, NetworkMode::LocalOnly);
        else s.choose(NetworkMode::LocalOnly);
        for (int i = 0; i < 1000 && !done.load(); ++i) QTest::qWait(10);
        *tookMs = clock.elapsed();
        if (!done.load()) giveUp();
        t.join();
    }
    void runningSend(const char* stream, bool otherWindow, CliSendOutcome* out) {
        Studio s;
        QVERIFY(s.open(NetworkMode::ApprovedRemote, "hang", stream));
        QVERIFY(s.route->recordConsent("proj-1").ok());
        auto p = s.prepare();
        QVERIFY2(p.ok(), p.ok() ? "" : p.error().code.c_str());
        qint64 took = 0;
        bool ready = false;
        whileRunning(s, otherWindow, [&] { return QFileInfo::exists(s.mark); }, [&] { *out = s.route->send(p.value(), reading()); },
                     [&] { s.route->cancel(); }, &took, &ready);
        QVERIFY2(ready, "the stand-in did not write its stream in time");
        QVERIFY2(took < 8000, "the running Claude Code program was not ended by \"Local only\"");
        QVERIFY(out->started);
        QCOMPARE(s.starts(), 1);  // nothing sent again
    }

    // A Claude Code batch of one song, planned on the Song factory Run page.
    static bool planOnRunPage(Studio& s, FactoryRunPage* page) {
        auto* panel = s.w->findChild<FactoryPanel*>();
        if (!panel) return false;
        page->setSynchronous(true);
        panel->setRunDir(s.d.filePath("run"));
        auto put = [&](const char* name, const QByteArray& text) {
            QFile f(s.d.filePath(QString::fromLatin1(name)));
            return f.open(QIODevice::WriteOnly) && f.write(text) == text.size();
        };
        if (!put("cli-arm.json", QByteArray(R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","cli_version":")") +
                                     QByteArray::fromStdString(s.route->program()->cliVersion) + "\"}") ||
            !put("cells.json", R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"One","brief":"a fast funk song","seed":1}]})"))
            return false;
        page->findChild<QLineEdit*>(QStringLiteral("factoryArmFile"))->setText(s.d.filePath("cli-arm.json"));
        page->findChild<QLineEdit*>(QStringLiteral("factoryPoolFile"))->setText(s.d.filePath("cells.json"));
        return page->plan();
    }
    // The person clicks `button`: the network mode list of the Models panel is in front and has the keyboard; the click changed
    // no mode. "" or what is wrong.
    static QString leadsToSetting(Studio& s, QPushButton* button) {
        if (!button) return "there is no button";
        if (button->isHidden()) return "the button is not shown";
        if (button->text().isEmpty() || button->accessibleName().isEmpty()) return "the button has no name";
        if (button->isDefault() || button->autoDefault()) return "Enter would press the button";
        button->click();
        QComboBox* list = nullptr;
        for (int i = 0; i < 200; ++i) {
            QTest::qWait(10);
            list = s.w->models()->findChild<QComboBox*>(QStringLiteral("networkMode"));
            if (list && list->isVisible() && list->window()->focusWidget() == list) break;
        }
        if (!list) return "the Models panel has no network mode list";
        if (!list->isVisible()) {  // which window holds it, and what hides it (the joint run of 23 December)
            QWidget* win = list->window();
            QString hidden;
            for (QWidget* p = list; p && p != win; p = p->parentWidget())
                if (p->isHidden()) hidden += QString::fromLatin1(p->metaObject()->className()) + "(" + p->objectName() + ") ";
            return QString::fromLatin1("the network mode list is not shown (in %1 %2, window %3; hidden: %4)")
                .arg(QString::fromLatin1(win->metaObject()->className()), win->objectName(),
                     win->isVisible() ? QStringLiteral("visible") : QStringLiteral("not visible"), hidden);
        }
        if (list->window()->focusWidget() != list) return "the network mode list does not have the keyboard";
        if (list->visibleRegion().isEmpty()) return "the network mode list is scrolled out of sight";
        QSettings st(s.d.filePath("settings.ini"), QSettings::IniFormat);
        if (loadNetworkSettings(st).mode != NetworkMode::LocalOnly) return "the button changed the mode";
        return {};
    }

private slots:
    void refusalLeadsToSetting() {
        const auto named = [](QWidget* in, const char* name) { return in->findChild<QPushButton*>(QString::fromLatin1(name)); };
        for (const char* const place : {"preview", "ask", "run", "verbs", "song", "settings", "settings window"}) {
            Studio s;
            QVERIFY(s.open(NetworkMode::ApprovedRemote, "replay", "factory_one_reply.jsonl"));
            s.w->show();
            QVERIFY(QTest::qWaitForWindowExposed(s.w.get()));
            QString bad;
            const std::string where = place;
            if (where == "preview") {
                auto early = s.prepare();
                QVERIFY2(early.ok(), early.ok() ? "" : early.error().code.c_str());
                CliSendPreviewDialog dlg(*s.route, early.value(), s.w.get(), [](const QString&) { return false; });
                auto* b = named(&dlg, "cliPreviewOpenNetworkMode");
                QVERIFY2(b, "the send preview has no button that leads to the network mode");
                QVERIFY(b->isHidden());  // nothing is refused yet
                dlg.open();
                s.choose(NetworkMode::LocalOnly);
                QCOMPARE(dlg.pressSend(), QString(kCode));
                bad = leadsToSetting(s, b);
                QVERIFY2(!dlg.isVisible(), "the open preview keeps the person from the setting");
            } else if (where == "ask") {
                FactoryAskView::Env env = FactoryAskView::cliEnv(s.route);
                env.runsFolder = s.d.filePath("runs");
                env.author = QStringLiteral("tester");
                FactoryAskView v(env, s.w.get());
                auto batch = ai::parseBatchRequest("make 3 funk songs");
                QVERIFY(batch.ok() && batch.value());
                QVERIFY(v.plan(*batch.value()));
                auto* b = named(&v, "factoryAskOpenNetworkMode");
                QVERIFY2(b, "the batch view has no button that leads to the network mode");
                QVERIFY(b->isHidden());
                v.show();
                s.choose(NetworkMode::LocalOnly);
                QVERIFY(v.approve());
                QVERIFY(v.waitIdle(120000));
                QCOMPARE(v.runCode(), QString(kCode));
                bad = leadsToSetting(s, b);
                QCOMPARE(v.runState(), QString("paused"));  // the batch waits; Resume is the person's
                // The person chooses Approved remote and resumes: the old refusal and its button are gone.
                s.choose(NetworkMode::ApprovedRemote);
                QVERIFY(v.resume());
                QVERIFY(b->isHidden());
                QVERIFY(v.waitIdle(120000));
            } else if (where == "run") {
                auto* page = s.w->findChild<FactoryRunPage*>();
                QVERIFY(page && planOnRunPage(s, page));
                auto* b = named(page, "factoryRunOpenNetworkMode");
                QVERIFY2(b, "the Run page has no button that leads to the network mode");
                QVERIFY(b->isHidden());
                s.choose(NetworkMode::LocalOnly);
                QVERIFY(!page->start());
                bad = leadsToSetting(s, b);
            } else if (where == "verbs") {
                s.choose(NetworkMode::LocalOnly);
                ws::MemoryWorkspaceStore store;
                ws::WorkspaceService service = ws::WorkspaceService::create(store, "verbs").take();
                AiVerbPanel panel(service, "main", s.w.get());
                panel.setTransport(std::make_shared<CliRouteVerbTransport>(s.route, s.d.filePath("data")));
                panel.setVerb(ai::verbs::Verb::Create);
                panel.setSentence("an industrial metal song at 140 BPM with a half-time bridge");
                auto* b = named(&panel, "aiVerbOpenNetworkMode");
                QVERIFY2(b, "the AI verbs panel has no button that leads to the network mode");
                QVERIFY(panel.prepare());
                QVERIFY(b->isHidden());
                QVERIFY(panel.confirmSend());
                QTRY_VERIFY_WITH_TIMEOUT(!panel.busy() && !b->isHidden(), 20000);
                QVERIFY2(panel.statusText().contains(QString(kCode)), qPrintable(panel.statusText()));
                bad = leadsToSetting(s, b);
            } else if (where == "song") {
                // The AI song flow: its plan request is refused as the guard refuses any online provider in this mode.
                s.choose(NetworkMode::LocalOnly);
                AiSongFlow* flow = s.w->studioShell()->aiSongFlow();
                auto* panel = s.w->findChild<AiSongFlowPanel*>();
                QVERIFY(flow && panel);
                ai::StructuredResponse refusedReply;
                refusedReply.ok = false;
                refusedReply.failure = ai::makeFailure(ai::FailureKind::PolicyRefused, kCode, "\"Local only\" is chosen; nothing was sent");
                auto mock = std::make_shared<ai::ScriptedModelProvider>("scripted-refusal", ai::localCompatibleCapabilities(false),
                                                                        std::vector<ai::StructuredResponse>{refusedReply});
                flow->setProviderSource([mock] { return AiSongFlow::Connection{mock, {}, {}}; });
                flow->setBriefSource([] {
                    composer::SongBrief brief;
                    brief.prompt = "a warm evening song";
                    return brief;
                });
                auto* b = named(panel, "aiSongOpenNetworkMode");
                QVERIFY2(b, "the AI song flow has no button that leads to the network mode");
                QVERIFY(b->isHidden());
                QVERIFY2(flow->askForPlan(), qPrintable(flow->statusText()));
                flow->waitForIdle();
                QVERIFY2(flow->statusText().contains(QString(kCode)), qPrintable(flow->statusText()));
                bad = leadsToSetting(s, b);
            } else {
                // "settings window": the Models panel was already moved into Settings > AI.
                if (where == "settings window") {
                    auto* wiring = s.w->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly);
                    QVERIFY(wiring);  // its AI page looks for a local model: a scripted answer, no socket
                    wiring->setDetectRunner([](const LocalDetectOptions&, const std::atomic<bool>&) { return LocalDetectResult(); });
                    SettingsWindow* sw = settingsWindowFor(s.w.get());
                    QVERIFY(sw && sw->openSection(QStringLiteral("ai")));
                }
                CliRouteSettingsPanel panel(s.route, {}, s.w.get());
                auto* b = named(&panel, "cliRouteOpenNetworkMode");
                QVERIFY2(b, "the Claude Code settings have no button that leads to the network mode");
                QVERIFY(b->isHidden());
                s.choose(NetworkMode::Offline);  // networking off is another refusal, with its own words
                QVERIFY(panel.findProgram().contains(QStringLiteral("net.offline")));
                QVERIFY(b->isHidden());
                s.choose(NetworkMode::LocalOnly);
                QVERIFY(panel.findProgram().contains(QString(kCode)));
                bad = leadsToSetting(s, b);
                (void)panel.applySettings();
                QVERIFY(b->isHidden());  // the refusal is no longer what the panel says
            }
            QVERIFY2(bad.isEmpty(), qPrintable(QString::fromStdString(where) + ": " + bad));
            QVERIFY(where == "ask" || s.starts() == 0);
        }
    }
    void refusesEveryRoute() {
        Studio s;
        QVERIFY(s.open(NetworkMode::ApprovedRemote));
        s.choose(NetworkMode::LocalOnly);
        QString bad;
        auto p = s.prepare();
        QVERIFY2(!p.ok(), "a send was prepared although \"Local only\" is chosen");
        QVERIFY2((bad = wrongRefusal(p.error().code, p.error().message)).isEmpty(), qPrintable(bad));
        CliRouteVerbTransport verbs(s.route, s.d.filePath("data"), [](CliSendPreviewDialog&) -> std::optional<CliSendOutcome> {
            qWarning("a preview opened under \"Local only\"");
            return std::nullopt;
        });
        ai::verbs::VerbRequest req;
        req.content = ai::SongContent::noSong();
        req.verb = ai::verbs::Verb::Ask;
        req.text = "make the chorus brighter";
        QCOMPARE(QString::fromStdString(verbs.send(req).failureCode), QString(kCode));
        auto env = FactoryAskView::envFor(s.w.get());
        QVERIFY(env && env->arm && env->resolve);
        auto planned = env->arm();
        QVERIFY(!planned.ok());
        QVERIFY2((bad = wrongRefusal(planned.error().code, planned.error().message)).isEmpty(), qPrintable(bad));
        auto made = env->resolve(s.arm(), s.folder("run"));
        QVERIFY(!made.ok());
        QVERIFY2((bad = wrongRefusal(made.error().code, made.error().message)).isEmpty(), qPrintable(bad));
        auto usage = s.route->readUsage();
        QVERIFY(!usage.ok());
        QVERIFY2((bad = wrongRefusal(usage.error().code, usage.error().message)).isEmpty(), qPrintable(bad));
        int finds = 0;
        CliRouteSettingsPanel panel(s.route, [&finds](const QString&) -> std::optional<CliProgram> {
            ++finds;
            return std::nullopt;
        });
        const QString found = panel.findProgram();
        QVERIFY2(found.contains(QString(kCode)), qPrintable(found));
        QCOMPARE(finds, 0);
        QCOMPARE(s.starts(), 0);
        QCOMPARE(s.route->programStarts(), 0);
        // Offline chosen next keeps its own name, and no longer advises "Local only" for Claude Code.
        s.choose(NetworkMode::Offline);
        auto off = s.prepare();
        QVERIFY(!off.ok());
        QCOMPARE(QString::fromStdString(off.error().code), QString("net.offline"));
        const QString text = QString::fromStdString(off.error().message);
        QVERIFY2(text.contains("Approved remote in Models > Network mode") && !text.contains("Local only"), qPrintable(text));
    }
    void sendOfEarlierPreviewRefused() {
        Studio s;
        QVERIFY(s.open(NetworkMode::ApprovedRemote));
        auto early = s.prepare();
        QVERIFY2(early.ok(), early.ok() ? "" : early.error().code.c_str());
        s.choose(NetworkMode::LocalOnly);
        bool asked = false;
        CliSendPreviewDialog dlg(*s.route, early.value(), nullptr, [&asked](const QString&) {
            asked = true;
            return false;
        });
        QCOMPARE(dlg.pressSend(), QString(kCode));
        QVERIFY2(!asked, "consent was asked although the send is refused");
        const auto out = s.route->send(early.value(), reading());
        const QString bad = wrongRefusal(out.decision.code, out.decision.message);
        QVERIFY2(bad.isEmpty(), qPrintable(bad));
        QVERIFY(!out.started);
        QCOMPARE(s.starts(), 0);
    }
    void runPageRefused() {
        Studio s;
        QVERIFY(s.open(NetworkMode::ApprovedRemote));
        auto* page = s.w->findChild<FactoryRunPage*>();
        QVERIFY(page);
        const QString run = s.d.filePath("run");
        QVERIFY2(planOnRunPage(s, page), qPrintable(page->runStateText()));
        s.choose(NetworkMode::LocalOnly);
        QVERIFY(!page->start());
        QCOMPARE(page->lastCode(), QString(kCode));
        QVERIFY(!std::filesystem::exists(ai::factory::attemptFolder(run.toStdString(), 1, 1)));
        QCOMPARE(s.starts(), 0);
    }
    void askStepPaused() {
        Studio s;
        QVERIFY(s.open(NetworkMode::ApprovedRemote, "replay", "factory_one_reply.jsonl"));
        FactoryAskView::Env env = FactoryAskView::cliEnv(s.route);
        env.runsFolder = s.d.filePath("runs");
        env.author = QStringLiteral("tester");
        FactoryAskView v(env);
        auto batch = ai::parseBatchRequest("make 3 funk songs");
        QVERIFY(batch.ok() && batch.value());
        QVERIFY(v.plan(*batch.value()));
        s.choose(NetworkMode::LocalOnly);
        QVERIFY(v.approve());
        QVERIFY(v.waitIdle(120000));
        QVERIFY2(v.runState() == "paused", qPrintable(v.runState() + ": " + v.statusText()));
        QCOMPARE(v.runCode(), QString(kCode));
        QCOMPARE(s.starts(), 0);
        QTest::qWait(1000);
        QCOMPARE(s.starts(), 0);  // nothing goes on by itself
        s.choose(NetworkMode::ApprovedRemote);
        QVERIFY(v.resume());
        QVERIFY(v.waitIdle(120000));
        QVERIFY2(v.runState() == "done", qPrintable(v.runState() + ": " + v.statusText()));
        QCOMPARE(v.sendsTotal(), 3);
    }
    void laterSongRefused() {
        for (const bool runPage : {false, true}) {
            Studio s;
            QVERIFY(s.open(NetworkMode::ApprovedRemote));
            auto env = FactoryAskView::envFor(s.w.get());
            auto* page = s.w->findChild<FactoryRunPage*>();
            QVERIFY(env && env->resolve && page && page->routeResolver());
            const ai::factory::RouteResolver resolve = runPage ? page->routeResolver() : env->resolve;
            auto made = resolve(s.arm(), s.folder("run"));
            QVERIFY2(made.ok(), made.ok() ? "" : made.error().code.c_str());
            QVERIFY(!made.value()->sendHold());
            storeMode(s.d, NetworkMode::LocalOnly);  // another window
            const auto hold = made.value()->sendHold();  // the batch pauses before it takes the next song
            QVERIFY(hold);
            QCOMPARE(QString::fromStdString(hold->code), QString(kCode));
            const auto out = made.value()->makeSender()->send(songRequest(), s.folder("attempt"));
            QVERIFY(!out.response.ok);
            const QString bad = wrongRefusal(out.response.failure.code, out.response.failure.message);
            QVERIFY2(bad.isEmpty(), qPrintable(bad));
            QVERIFY(!out.reachedModel.value_or(false));
            QCOMPARE(s.starts(), 0);
        }
    }
    // MG-4858: a song of the Ask view and of the Run page leaves the login's usage record at its start, as the send window does (no usage
    // was read here). Once that record is lost, the next song is refused at its last look.
    void songStartLeavesTheUsageRecord() {
        for (const bool runPage : {false, true}) {
            Studio s;
            QVERIFY(s.open(NetworkMode::ApprovedRemote));
            auto env = FactoryAskView::envFor(s.w.get());
            auto* page = s.w->findChild<FactoryRunPage*>();
            QVERIFY(env && env->resolve && page && page->routeResolver());
            auto made = (runPage ? page->routeResolver() : env->resolve)(s.arm(), s.folder("run"));
            QVERIFY2(made.ok(), made.ok() ? "" : made.error().code.c_str());
            const QDir share(s.d.filePath("share"));
            const QStringList kind = {"midigenesis-claude-usage-state-v4-*.json"};
            QVERIFY(share.entryList(kind, QDir::Files).isEmpty());
            const auto first = made.value()->makeSender()->send(songRequest(), s.folder("attempt"));
            QVERIFY2(first.reachedModel.value_or(false), first.response.failure.message.c_str());
            const QStringList records = share.entryList(kind, QDir::Files);
            QCOMPARE(records.size(), 1);
            QVERIFY(QFile::remove(share.filePath(records[0])));
            const int before = s.starts();
            const auto second = made.value()->makeSender()->send(songRequest(), s.folder("attempt-2"));
            QVERIFY(!second.reachedModel.value_or(false));
            QCOMPARE(QString::fromStdString(second.response.failure.code), QString("cli.usage.state_missing"));
            QCOMPARE(s.starts(), before);
        }
    }
    void localOnlyJustBeforeStart() {
        Studio s;
        QVERIFY(s.open(NetworkMode::ApprovedRemote));
        QVERIFY(s.route->recordConsent("proj-1").ok());
        auto p = s.prepare();
        QVERIFY2(p.ok(), p.ok() ? "" : p.error().code.c_str());
        // The studio's own check; "Local only" is stored after its first look at the settings.
        std::atomic<int> looks{0};
        s.route->setOfflineCheck([&, check = s.route->offlineCheck()] {
            auto now = check();
            if (++looks == 1) storeMode(s.d, NetworkMode::LocalOnly);
            return now;
        });
        const auto out = s.route->send(p.value(), reading());
        QVERIFY(!out.started);
        const QString bad = wrongRefusal(out.decision.code, out.decision.message);
        QVERIFY2(bad.isEmpty(), qPrintable(bad));
        QCOMPARE(s.starts(), 0);
        QCOMPARE(s.route->state().personalCallsStarted, std::int64_t(0));
        s.route->setOfflineCheck({});
    }
    void runningSendStopped() {
        for (const bool otherWindow : {false, true}) {
            CliSendOutcome out;
            runningSend("truncated.jsonl", otherWindow, &out);
            if (QTest::currentTestFailed()) return;
            QVERIFY(!out.response.ok);
            const QString bad = wrongStop(out.response.failure.code, out.response.failure.message);
            QVERIFY2(bad.isEmpty(), qPrintable(bad));
            QCOMPARE(QString::fromStdString(out.callRecord["failure_code"].asString()), QString(kCode));
        }
    }
    void runningCompleteAnswerKept() {
        for (const bool otherWindow : {false, true}) {
            CliSendOutcome out;
            runningSend("success.jsonl", otherWindow, &out);
            if (QTest::currentTestFailed()) return;
            QVERIFY2(out.response.ok, out.response.failure.code.c_str());
            QCOMPARE(QString::fromStdString(out.response.text), completeText());
        }
    }
    void runningSongStopped() {
        Studio s;
        QVERIFY(s.open(NetworkMode::ApprovedRemote, "hang", "truncated.jsonl"));
        auto* page = s.w->findChild<FactoryRunPage*>();
        QVERIFY(page && page->routeResolver());
        auto made = page->routeResolver()(s.arm(), s.folder("run"));
        QVERIFY2(made.ok(), made.ok() ? "" : made.error().code.c_str());
        auto sender = made.value()->makeSender();
        const auto attempt = s.folder("attempt");
        ai::factory::SendOutcome out;
        qint64 took = 0;
        bool ready = false;
        // Not stopped, the arm's limit of 20 s ends the stand-in.
        whileRunning(s, false, [&] { return QFileInfo::exists(s.mark); }, [&] { out = sender->send(songRequest(), attempt); }, [] {}, &took, &ready);
        QVERIFY2(ready, "the stand-in did not write its stream in time");
        QVERIFY2(took < 8000, "the running song was not ended by \"Local only\"");
        QVERIFY(!out.response.ok);
        const QString bad = wrongStop(out.response.failure.code, out.response.failure.message);
        QVERIFY2(bad.isEmpty(), qPrintable(bad));
        QVERIFY(out.reachedModel.value_or(false));
        QCOMPARE(s.starts(), 1);
    }
    void turnedOffSongNamed() {
        Studio s;
        QVERIFY(s.open(std::nullopt, "hang", "truncated.jsonl"));
        StudioAiConnection* conn = findStudioAiConnection(s.w.get());
        auto* page = s.w->findChild<FactoryRunPage*>();
        QVERIFY(conn && page && page->routeResolver());
        conn->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look for a local model
        conn->setDetectRunner([](const LocalDetectOptions& o, const std::atomic<bool>&) {  // scripted: no socket
            LocalModelOffer offer;
            offer.model.id = offer.model.displayName = QStringLiteral("test-local");
            offer.model.loaded = offer.model.loadedKnown = true;
            offer.model.loadedContextTokens = 32768;
            offer.model.baseUrl = QStringLiteral("http://127.0.0.1:1234/v1");
            offer.model.source = ListSource::NativeV1;
            offer.params = deriveLocalParameters(offer.model);
            offer.label = QStringLiteral("Use local model test-local");
            LocalDetectResult r;
            r.trigger = o.trigger;
            r.state = DetectState::Found;
            r.offer = offer;
            return r;
        });
        s.w->show();
        QVERIFY(QTest::qWaitForWindowExposed(s.w.get()));
        const auto question = [&]() -> LocalModelOfferDialog* {
            if (!s.w->studioShell()->connectAi()) return nullptr;
            for (int i = 0; i < 300; ++i) {
                for (auto* dlg : s.w->findChildren<LocalModelOfferDialog*>())
                    if (dlg->isVisible()) return dlg;
                QTest::qWait(20);
            }
            return nullptr;
        };
        const auto textOf = [](LocalModelOfferDialog* dlg) {
            QString all;
            for (const auto* l : dlg->findChildren<QLabel*>()) all += l->text() + QLatin1Char('\n');
            return all;
        };
        auto made = page->routeResolver()(s.arm(), s.folder("run"));
        QVERIFY2(made.ok(), made.ok() ? "" : made.error().code.c_str());
        auto sender = made.value()->makeSender();
        const auto attempt = s.folder("attempt");
        // Claude Code is off and nothing of it runs: the question does not speak of a song.
        QVERIFY(s.route->choose(false).ok());
        LocalModelOfferDialog* dlg = question();
        QVERIFY(dlg);
        QVERIFY2(!textOf(dlg).contains("may be charged"), qPrintable(textOf(dlg)));
        dlg->cancelButton()->click();
        QTest::qWait(50);
        QVERIFY(s.route->choose(true).ok());

        ai::factory::SendOutcome out;
        std::atomic<bool> done{false};
        std::thread song([&] {
            out = sender->send(songRequest(), attempt);
            done = true;
        });
        struct Join {  // also when a check below fails; the arm's limit of 20 s ends the stand-in then
            std::thread& t;
            ~Join() {
                if (t.joinable()) t.join();
            }
        } join{song};
        for (int i = 0; i < 2000 && !QFileInfo::exists(s.mark); ++i) QTest::qWait(10);
        QVERIFY2(QFileInfo::exists(s.mark), "the stand-in did not write its stream in time");
        QVERIFY(s.route->choose(false).ok());
        dlg = question();
        QVERIFY(dlg);
        const QString text = textOf(dlg);
        QVERIFY2(text.contains("sets the network mode to \"Local only\"") && text.contains("Claude Code is turned off") &&
                     text.contains("song or request") && text.contains("may be charged") && text.contains("not sent again"),
                 qPrintable(text));
        QVERIFY(!dlg->useButton()->isDefault() && !dlg->useButton()->autoDefault());  // the song is not ended by Enter
        QVERIFY(!done.load());  // asking stops nothing
        QElapsedTimer clock;
        clock.start();
        dlg->useButton()->click();
        for (int i = 0; i < 1000 && !done.load(); ++i) QTest::qWait(10);
        QVERIFY2(clock.elapsed() < 8000, "the running song was not ended by the answer");
        song.join();
        const QString bad = wrongStop(out.response.failure.code, out.response.failure.message);
        QVERIFY2(bad.isEmpty(), qPrintable(bad));
        QCOMPARE(s.starts(), 1);
    }
    void runningUsageReadingStopped() {
        Studio s;
        QVERIFY(s.open(NetworkMode::ApprovedRemote, "usage_hang"));
        s.route->setUsageReadTimeoutMs(20000);
        Result<ai::UsageReading> r = Error{"x", "x"};
        qint64 took = 0;
        bool ready = false;
        whileRunning(s, true, [&] { return s.starts() > 0; }, [&] { const ConsentGiven yes; r = s.route->readUsage(); }, [] {}, &took, &ready);
        QVERIFY2(ready, "the usage reading did not start in time");
        QVERIFY2(took < 8000, "the running usage reading was not ended by \"Local only\"");
        QVERIFY(!r.ok());
        const QString bad = wrongStop(r.error().code, r.error().message);
        QVERIFY2(bad.isEmpty(), qPrintable(bad));
        QCOMPARE(s.starts(), 1);
        // It is no failed reading of the login: under Approved remote the next one starts at once.
        storeMode(s.d, NetworkMode::ApprovedRemote);
        CliProgram prog = *s.route->program();
        prog.extraEnv["FAKE_CLAUDE_MODE"] = "replay";
        s.route->setProgram(prog);
        auto next = s.route->readUsage();
        QVERIFY2(next.ok(), next.ok() ? "" : next.error().message.c_str());
    }
    void othersWorkAsBefore() {
        for (const std::optional<NetworkMode> stored : {std::optional<NetworkMode>(), std::optional<NetworkMode>(NetworkMode::ApprovedRemote)}) {
            Studio s;
            QVERIFY(s.open(stored));
            QVERIFY(s.route->recordConsent("proj-1").ok());
            auto p = s.prepare();
            QVERIFY2(p.ok(), p.ok() ? "" : p.error().code.c_str());
            QCOMPARE(p.value().networkModeChosen, stored.has_value());
            const auto out = s.route->send(p.value(), reading());
            QVERIFY2(out.started && out.response.ok, (out.decision.code + " " + out.response.failure.code).c_str());
            QCOMPARE(s.starts(), 1);
        }
    }
};

MG_QTEST_MAIN(test_local_only_stops_claude_code, TestLocalOnlyStopsClaudeCode)
#include "test_local_only_stops_claude_code.moc"
