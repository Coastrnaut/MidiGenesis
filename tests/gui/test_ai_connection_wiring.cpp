// MG-590 connection status wiring in a real studio window (offscreen, Studio 2.0 shell): the indicator sits in the
// status bar, real chain sends through the window's provider factory (mock adapter via the factory test seam) feed it,
// failures post to the MG-537 alert history, and Retry runs one check of the same provider through an injected checker.
// No provider, LM Studio or network is contacted.
#include "mg_test_main.h"
#include <QApplication>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>
#include <atomic>

#include "accessible_alerts.h"
#include "ai_connection_wiring.h"
#include "ai_settings_page.h"
#include "connection_status_indicator.h"
#include "mainwindow.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/qt/midi_devices.h"
#include "midigenesis/qt/provider_factory.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.midiInputPortFactory = [] { return std::unique_ptr<qt::MidiInputPort>(new qt::MockMidiInputPort()); };
    o.midiOutputPortFactory = [] { return std::unique_ptr<qt::MidiOutputPort>(new qt::MockMidiOutputPort()); };
    o.shell = "studio2";
    return o;
}
StructuredResponse okResponse() {
    StructuredResponse r;
    r.ok = true;
    r.text = "ok";
    r.stopReason = StopReason::EndTurn;
    r.model = "mock-model";
    return r;
}
StructuredRequest request() {
    StructuredRequest r;
    r.content = mg::ai::SongContent::noSong();
    r.model = "mock-model";
    r.system = "s";
    r.turns = {{"user", "u", {}, {}}};
    r.maxTokens = 8;
    return r;
}
}  // namespace

class TestAiConnectionWiring : public QObject {
    Q_OBJECT
private slots:
    void statusBarShowsOfflineAtStart();
    void realSendsFeedTheStatus();
    void retryRunsOneCheckOfTheSameProvider();
    void aiSettingsButtonOpensThePage();  // MG-591
};

void TestAiConnectionWiring::statusBarShowsOfflineAtStart() {
    QTemporaryDir dir;
    MainWindow w(opts(dir));
    auto* wiring = w.findChild<AiConnectionWiring*>("aiConnectionWiring");
    QVERIFY(wiring);  // installed by the Studio 2.0 shell
    QVERIFY(wiring == installAiConnectionStatus(&w, QString()));  // once per window
    auto* ind = w.statusBar()->findChild<ConnectionStatusIndicator*>("aiConnectionStatus");
    QVERIFY(ind);
    QCOMPARE(ind->text(), QString("AI: offline"));
    QVERIFY(ind->retryButton()->isHidden());
}

void TestAiConnectionWiring::realSendsFeedTheStatus() {
    QTemporaryDir dir;
    MainWindow w(opts(dir));
    auto* wiring = w.findChild<AiConnectionWiring*>("aiConnectionWiring");
    QVERIFY(wiring);
    w.providerFactory().setAdapterBuilder([](const qt::AdapterSpec&) -> std::unique_ptr<ModelProvider> {
        StructuredResponse fail;
        fail.failure = makeFailure(FailureKind::RateLimited, "http.429", "scripted", 429);
        return std::make_unique<ScriptedModelProvider>("mock-adapter", localCompatibleCapabilities(false),
                                                       std::vector<StructuredResponse>{okResponse(), fail});
    });
    qt::ProviderChainOptions o;
    o.entry = qt::ProviderEntryPoint::Test;
    qt::LlmEndpointConfig c;
    c.baseUrl = "http://127.0.0.1:9/v1";
    c.model = "mock-model";
    c.maxTokens = 64;
    o.local = c;
    auto chain = w.providerFactory().build(std::move(o));
    QVERIFY(chain.ok());
    // The observer may be called from a job thread; here the send runs on a worker thread like the studio's jobs.
    std::atomic<bool> done{false};
    QThread* t = QThread::create([&] { (void)chain.value()->send(request()); done = true; });
    t->start();
    QTRY_VERIFY(done.load());
    t->wait();
    delete t;
    QTRY_COMPARE(wiring->indicator()->text(), QString("AI: connected, Local model, mock-model"));
    const auto before = w.alertCenter()->history().size();
    (void)chain.value()->send(request());  // the scripted 429
    QTRY_COMPARE(wiring->indicator()->text(), QString("AI: paused (rate limit), working offline"));
    QVERIFY(!wiring->indicator()->retryButton()->isHidden());
    QVERIFY(w.alertCenter()->history().size() > before);
    QCOMPARE(w.alertCenter()->history().back().level, AlertLevel::Assertive);
    QVERIFY(w.alertCenter()->history().back().text.contains("continues offline"));
}

void TestAiConnectionWiring::retryRunsOneCheckOfTheSameProvider() {
    QTemporaryDir dir;
    MainWindow w(opts(dir));
    auto* wiring = w.findChild<AiConnectionWiring*>("aiConnectionWiring");
    QVERIFY(wiring);
    std::atomic<int> localChecks{0}, claudeChecks{0};
    wiring->setLocalChecker([&] {
        ++localChecks;
        AiConnectionWiring::CheckResult r;
        r.ok = true;
        r.model = "qwen/qwen3.8-27b";
        return r;
    });
    wiring->setClaudeChecker([&] {
        ++claudeChecks;
        return AiConnectionWiring::CheckResult{};
    });
    qt::ChainOutcome start;
    start.kind = ProviderKind::LocalCompatible;
    start.model = "qwen/qwen3.8-27b";
    wiring->apply(start);
    qt::ChainOutcome failed = start;
    failed.finished = true;
    failed.failure = makeFailure(FailureKind::Network, "net.unreachable", "scripted");
    wiring->apply(failed);
    // MG-2299: a local network failure is named "local model unavailable" (was "not reachable").
    QCOMPARE(wiring->indicator()->text(), QString("AI: error (local model unavailable), working offline"));
    QTest::mouseClick(wiring->indicator()->retryButton(), Qt::LeftButton);
    QTRY_COMPARE(wiring->indicator()->text(), QString("AI: connected, Local model, qwen/qwen3.8-27b"));
    QCOMPARE(localChecks.load(), 1);
    QCOMPARE(claudeChecks.load(), 0);  // never another provider
    QCOMPARE(wiring->checksStarted(), 1);
}

void TestAiConnectionWiring::aiSettingsButtonOpensThePage() {
    QTemporaryDir dir;
    MainWindow w(opts(dir));
    auto* wiring = w.findChild<AiConnectionWiring*>("aiConnectionWiring");
    QVERIFY(wiring);
    std::atomic<int> detects{0};
    // Scripted detection (mock): opening the page must never reach a real local server from a test.
    wiring->setDetectRunner([&detects](const qt::LocalDetectOptions& o, const std::atomic<bool>&) {
        ++detects;
        qt::LocalDetectResult r;
        r.trigger = o.trigger;
        r.state = qt::DetectState::NoServer;
        return r;
    });
    auto* button = w.statusBar()->findChild<QToolButton*>("aiSettingsButton");
    QVERIFY(button);
    QCOMPARE(button->focusPolicy(), Qt::StrongFocus);
    QVERIFY(!button->accessibleName().isEmpty());
    AiSettingsPage* page = wiring->openAiSettings();
    QVERIFY(page);
    QCOMPARE(page->objectName(), QString("aiSettingsPage"));
    QTRY_COMPARE(detects.load(), 1);  // opening the page is the request to look (AiSettingsOpened)
    QVERIFY(wiring->openAiSettings() == page);  // one page per window
}

MG_QTEST_MAIN(test_ai_connection_wiring, TestAiConnectionWiring)
#include "test_ai_connection_wiring.moc"
