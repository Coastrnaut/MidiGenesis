// MG-4071: choosing Offline (or removing an approved host or LAN server) stops the studio from sending with the kept
// provider. An offscreen Studio 2.0 window over a real song workspace folder; the only model server is a planted MOCK
// loopback "LM Studio" on a random port (never 1234), the key store is in memory and holds nothing. No outbound
// connection: the LAN server and the approved host are never contacted, only their kept copies are checked.
// Cases:
//   offlineFromModelsPanel   plan once, Models > Network mode Offline, plan again: no new connection, net.offline.
//   offlineWrittenElsewhere  the same with the network settings written to the settings file without the Models panel
//                            (only the route key protects this path).
//   runningRequestCancelled  a plan request that is still waiting is cancelled when Offline is chosen; the plan that
//                            arrived before stays shown for review (FR-003).
//   hostAndLanServerRemoved  removing the allowlist host or the LAN server drops the kept provider (a new one is built).
//   routeKeyHasNetwork       the route key changes with the mode, the host and the LAN server; planted fault: a key
//                            that leaves the network settings out is caught.
#include "mg_test_main.h"
#include <QDockWidget>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPushButton>
#include <QSettings>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <functional>
#include <map>
#include <memory>

#include "../support/mock_http_server.h"
#include "ai_connection.h"
#include "ai_song_flow.h"
#include "brief_panel.h"
#include "mainwindow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/providersettings.h"
#include "panels.h"
#include "start_screen.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mgtest::MockHttpServer;

namespace {

class MemoryStore : public qt::CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        items[t] = s;
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory (test)"; }
};

MainWindow::Options opts(QTemporaryDir& d, std::shared_ptr<qt::CredentialStore> store) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath("offline-switch.mgworkspace");
    o.credentialStore = std::move(store);
    return o;
}

std::string exampleMgl() {
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") return e.text;
    return {};
}
const QByteArray kLoadedV1 = R"({"models":[
 {"type":"llm","publisher":"test","key":"test/mock-local-27b","display_name":"Mock Local 27B",
  "loaded_instances":[{"id":"test/mock-local-27b","config":{"context_length":66048,"parallel":1}}],"max_context_length":262144,
  "format":"gguf","capabilities":{"vision":false,"trained_for_tool_use":true}}
]})";
QByteArray chatCompletion(const std::string& text) {
    QJsonObject msg{{"role", "assistant"}, {"content", QString::fromStdString(text)}};
    QJsonObject choice{{"index", 0}, {"message", msg}, {"finish_reason", "stop"}};
    QJsonObject usage{{"prompt_tokens", 600}, {"completion_tokens", 100}, {"total_tokens", 700}};
    QJsonObject o{{"id", "chatcmpl-mock"}, {"object", "chat.completion"}, {"model", "test/mock-local-27b"}, {"choices", QJsonArray{choice}},
                  {"usage", usage}};
    return QJsonDocument(o).toJson(QJsonDocument::Compact);
}
MockHttpServer::Reply reply(int status, const QByteArray& body) {
    MockHttpServer::Reply r;
    r.status = status;
    r.reason = status == 200 ? "OK" : "Not Found";
    r.body = body;
    return r;
}
int port(const MockHttpServer& s) { return static_cast<int>(s.server.serverPort()); }

QWidget* tab(MainWindow& w, const char* id) {
    auto* tabs = w.findChild<QDockWidget*>("dockComposer")->findChild<QTabWidget*>("composerTabs");
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QLatin1String(id)) return tabs->widget(i);
    return nullptr;
}
void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
template <class T>
T* waitForChild(QObject* root) {
    T* found = nullptr;
    for (int i = 0; i < 300 && !found; ++i) {
        for (auto* c : root->findChildren<T*>())
            if (c->isVisible()) found = c;
        if (!found) QTest::qWait(20);
    }
    return found;
}
void writeNetwork(QTemporaryDir& d, const std::function<void(qt::NetworkSettings&)>& change) {
    QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
    qt::NetworkSettings n = qt::loadNetworkSettings(s);
    change(n);
    qt::saveNetworkSettings(s, n);
    s.sync();
}

// One studio window connected to the planted loopback server through the start screen ("Use local model"), with one plan
// received and shown for review. Everything a case needs afterwards.
struct Studio {
    QTemporaryDir d;
    std::shared_ptr<MemoryStore> store = std::make_shared<MemoryStore>();
    MockHttpServer lm;  // MOCK loopback "LM Studio" on a random port
    std::unique_ptr<MainWindow> w;
    StudioAiConnection* conn = nullptr;
    AiSongFlow* flow = nullptr;

    bool start() {
        lm.script = {reply(200, kLoadedV1), reply(200, chatCompletion(exampleMgl()))};
        lm.body = chatCompletion(exampleMgl());  // every later plan request gets the same plan
        w = std::make_unique<MainWindow>(opts(d, store));
        conn = findStudioAiConnection(w.get());
        if (!conn) return false;
        conn->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look for a local model
        conn->setDetectPorts({port(lm)});
        w->show();
        if (!QTest::qWaitForWindowExposed(w.get())) return false;
        StartScreenDialog* s = w->studioShell()->openStartScreen();
        s->composeAiButton()->click();
        auto* offer = waitForChild<LocalModelOfferDialog>(w.get());
        if (!offer) return false;
        offer->useButton()->click();
        for (int i = 0; i < 500 && s->isVisible(); ++i) QTest::qWait(20);
        auto* briefTab = qobject_cast<BriefPanel*>(tab(*w, "brief"));
        composer::SongBrief brief;
        brief.prompt = "A slow ambient piece with soft pads.";
        briefTab->setBrief(brief);
        auto* panel = qobject_cast<AiSongFlowPanel*>(tab(*w, "ai_song"));
        flow = w->studioShell()->aiSongFlow();
        if (!panel->triggerPrimary()) return false;
        for (int i = 0; i < 1000 && flow->isBusy(); ++i) QTest::qWait(20);
        settle();
        return flow->step() == composer::AiFlowStep::Review && lm.requests.size() == 2;
    }
    // Asks for a new plan and waits until the flow is idle again.
    void askAgain() {
        (void)flow->askForPlan();
        for (int i = 0; i < 1000 && flow->isBusy(); ++i) QTest::qWait(20);
        settle();
    }
};

}  // namespace

class TestOfflineSwitchStopsSending : public QObject {
    Q_OBJECT
private slots:
    void offlineFromModelsPanel();
    void offlineWrittenElsewhere();
    void runningRequestCancelled();
    void hostAndLanServerRemoved();
    void routeKeyHasNetwork();
};

void TestOfflineSwitchStopsSending::offlineFromModelsPanel() {
    Studio s;
    QVERIFY2(s.start(), s.flow ? qPrintable(s.flow->statusText()) : "studio did not start");
    // The kept provider really is reused while nothing changes: a second plan goes to the same server without a new chain.
    const int built = s.conn->chainsBuilt();
    s.askAgain();
    QCOMPARE(s.lm.requests.size(), 3);
    QCOMPARE(s.conn->chainsBuilt(), built);
    const int connections = s.lm.connections;
    ModelManager* m = s.w->models();
    QVERIFY(m);
    m->setNetworkMode(qt::NetworkMode::Offline);
    settle();
    s.askAgain();
    QVERIFY2(s.lm.connections == connections, qPrintable(QString("a new connection after Offline: %1 -> %2").arg(connections).arg(s.lm.connections)));
    QCOMPARE(s.lm.requests.size(), 3);
    QVERIFY2(s.flow->statusText().contains("net.offline") || s.flow->statusText().contains("offline mode"), qPrintable(s.flow->statusText()));
    qInfo("Offline from the Models panel: %d connections before and after, status: %s", connections, qPrintable(s.flow->statusText()));
}

void TestOfflineSwitchStopsSending::offlineWrittenElsewhere() {
    Studio s;
    QVERIFY2(s.start(), s.flow ? qPrintable(s.flow->statusText()) : "studio did not start");
    const int connections = s.lm.connections;
    // Another window (or any writer that does not go through this window's Models panel) turns networking off.
    writeNetwork(s.d, [](qt::NetworkSettings& n) { n.mode = qt::NetworkMode::Offline; });
    s.askAgain();
    QVERIFY2(s.lm.connections == connections, qPrintable(QString("a new connection after Offline: %1 -> %2").arg(connections).arg(s.lm.connections)));
    QCOMPARE(s.lm.requests.size(), 2);
    QVERIFY2(s.flow->statusText().contains("net.offline") || s.flow->statusText().contains("offline mode"), qPrintable(s.flow->statusText()));
}

void TestOfflineSwitchStopsSending::runningRequestCancelled() {
    Studio s;
    QVERIFY2(s.start(), s.flow ? qPrintable(s.flow->statusText()) : "studio did not start");
    const auto shown = s.flow->proposal();  // what arrived before: the plan under review
    QVERIFY(shown);
    s.lm.silent = true;  // the next plan request is received and never answered
    QVERIFY(s.flow->askForPlan());
    QTRY_VERIFY_WITH_TIMEOUT(s.lm.requests.size() == 3, 10000);
    QVERIFY(s.flow->isBusy());
    s.w->models()->setNetworkMode(qt::NetworkMode::Offline);
    QTRY_VERIFY_WITH_TIMEOUT(!s.flow->isBusy(), 10000);  // cancelled, not left to the 472 s timeout
    settle();
    QCOMPARE(s.lm.requests.size(), 3);  // nothing resent
    // FR-003: what already arrived is kept: the plan received before the cancelled request is still the one under review.
    QVERIFY2(s.flow->proposal(), "the plan that arrived before the cancel was dropped");
    QCOMPARE(QString::fromStdString(s.flow->proposal()->attempt), QString::fromStdString(shown->attempt));
    QCOMPARE(QString::fromStdString(s.flow->proposal()->mgl), QString::fromStdString(shown->mgl));
    // MG-4227 FR-008: the person reads that Offline stopped it and that it may be charged.
    const QString said = s.flow->statusText();
    QVERIFY2(said.contains("net.offline") && said.contains("may be charged"), qPrintable(said));
    qInfo("running request cancelled on Offline; status: %s", qPrintable(s.flow->statusText()));
}

void TestOfflineSwitchStopsSending::hostAndLanServerRemoved() {
    Studio s;
    QVERIFY2(s.start(), s.flow ? qPrintable(s.flow->statusText()) : "studio did not start");
    ModelManager* m = s.w->models();
    QVERIFY(m->addCustomHost("models.example.test", 443));
    QVERIFY(m->addLocalProfile("192.168.77.5", 1234, "studio LAN server (planted, never contacted)"));
    settle();
    // A provider is kept with the host and the LAN server approved (nothing is sent here).
    QVERIFY(s.conn->songConnection().provider);
    const int withBoth = s.conn->chainsBuilt();
    QVERIFY(s.conn->songConnection().provider);
    QCOMPARE(s.conn->chainsBuilt(), withBoth);  // kept while nothing changes
    // FR-004: a reload that stores the same network settings drops nothing.
    m->setNetworkMode(m->networkSettings().mode);
    settle();
    QVERIFY(s.conn->songConnection().provider);
    QCOMPARE(s.conn->chainsBuilt(), withBoth);
    m->removeLocalProfile(0);
    settle();
    QVERIFY(s.conn->songConnection().provider);
    QVERIFY2(s.conn->chainsBuilt() > withBoth, "the provider kept with the removed LAN server was reused");
    const int withHost = s.conn->chainsBuilt();
    int hostIndex = -1;
    for (int i = 0; i < int(m->networkSettings().allowlist.size()); ++i)
        if (m->networkSettings().allowlist[size_t(i)].host == "models.example.test") hostIndex = i;
    QVERIFY(hostIndex >= 0);
    m->removeAllowlistEntry(hostIndex);
    settle();
    QVERIFY(s.conn->songConnection().provider);
    QVERIFY2(s.conn->chainsBuilt() > withHost, "the provider kept with the removed host was reused");
    // What a send to the removed LAN server would meet now (judged without any network object).
    QCOMPARE(qt::evaluateEndpoint("http://192.168.77.5:1234/v1", m->networkSettings()).allowed, false);
    QCOMPARE(s.lm.requests.size(), 2);  // the plan server saw nothing more
}

void TestOfflineSwitchStopsSending::routeKeyHasNetwork() {
    qt::NetworkSettings base;
    base.mode = qt::NetworkMode::ApprovedRemote;
    base.allowlist.push_back({"models.example.test", 443, "host", false});
    base.localProfiles.push_back({"192.168.77.5", 1234, "lan"});
    qt::NetworkSettings offline = base;
    offline.mode = qt::NetworkMode::Offline;
    qt::NetworkSettings noHost = base;
    noHost.allowlist.clear();
    qt::NetworkSettings noLan = base;
    noLan.localProfiles.clear();
    qt::NetworkSettings otherPort = base;
    otherPort.localProfiles.front().port = 1235;
    const std::vector<qt::NetworkSettings> changed{offline, noHost, noLan, otherPort};
    using KeyFn = std::function<QString(const qt::NetworkSettings&)>;
    auto everyChangeSeen = [&](const KeyFn& key) {
        for (const auto& c : changed)
            if (key(c) == key(base)) return false;
        return key(base) == key(base);
    };
    QVERIFY2(everyChangeSeen([](const qt::NetworkSettings& n) { return networkSettingsKey(n); }), "the route key misses a network change");
    // Planted fault: the network settings left out of the key (the fault this feature removes) is caught.
    QVERIFY2(!everyChangeSeen([](const qt::NetworkSettings&) { return QString(); }), "planted fault (settings left out of the key) not caught");
    // Planted fault: only the mode in the key (a removed host or LAN server would be missed) is caught too.
    QVERIFY2(!everyChangeSeen([](const qt::NetworkSettings& n) { return qt::networkModeName(n.mode); }),
             "planted fault (only the mode in the key) not caught");
    qInfo("planted fault (network settings left out of the route key): caught");
}

MG_QTEST_MAIN(test_offline_switch_stops_sending, TestOfflineSwitchStopsSending)
#include "test_offline_switch_stops_sending.moc"
