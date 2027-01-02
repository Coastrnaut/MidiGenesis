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
#include <algorithm>
#include <atomic>

#include "accessible_alerts.h"
#include "ai_connection_wiring.h"
#include "ai_settings_page.h"
#include "connection_status_indicator.h"
#include "mainwindow.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/qt/midi_devices.h"
#include "midigenesis/core/score.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/shell/presentation.h"
#include "pianoroll_raster.h"
#include "studio_pages.h"
#include "studio_shell.h"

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
    void returnsToTheRollAfterRetry();  // MG-2559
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

// MG-2559 (R8-286 AC-1): after Retry the keyboard is back in the editor the person came from and the status line says what is
// edited there. Retry is reached with the Tab key, as a person does, and once with a click. The checks are scripted (mock).
void TestAiConnectionWiring::returnsToTheRollAfterRetry() {
    QTemporaryDir dir;
    MainWindow w(opts(dir));
    auto* wiring = w.findChild<AiConnectionWiring*>("aiConnectionWiring");
    QVERIFY(wiring);
    Composition song;
    Track bass;
    bass.id = song.allocateId();
    bass.name = "Bass";
    for (int n = 0; n < 4; ++n) bass.notes.push_back({song.allocateId(), Tick(n) * 480, 400, 40 + n, 90});
    song.tracks.push_back(bass);
    w.document()->setComposition(song, "test");
    w.resize(1400, 900);
    w.show();
    w.studioShell()->studioPages()->showPage(mg::shell::StudioPage::Edit);
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    LayeredRollWidget* roll = w.studioShell()->layeredRoll();
    QVERIFY(roll && roll->isVisible());
    QToolButton* retry = wiring->indicator()->retryButton();

    std::atomic<bool> ok{true}, go{true};
    wiring->setLocalChecker([&] {
        while (!go) QThread::msleep(5);
        AiConnectionWiring::CheckResult r;
        r.ok = ok;
        r.model = "mock-model";
        if (!ok) r.failure = makeFailure(FailureKind::Network, "net.unreachable", "scripted");
        return r;
    });
    const auto fail = [&](ProviderKind kind) {
        qt::ChainOutcome o;
        o.kind = kind;
        o.model = "mock-model";
        wiring->apply(o);
        o.finished = true;
        o.failure = makeFailure(FailureKind::Network, "net.unreachable", "scripted");
        wiring->apply(o);
    };
    const auto tabToRetry = [&] {
        for (int i = 0; i < 400 && !retry->hasFocus(); ++i) QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
        return retry->hasFocus();
    };
    const auto lines = [&] {
        const auto& h = w.alertCenter()->history();
        return std::count_if(h.begin(), h.end(), [](const auto& a) { return a.text.startsWith("Back to editing: "); });
    };
    const auto status = [&] { return w.statusBar()->currentMessage(); };
    const QString back = "Back to editing: " + roll->modeText();

    fail(ProviderKind::LocalCompatible);
    roll->setFocus();
    QTest::keyClick(roll, Qt::Key_Right);
    const auto before = toJson(w.document()->comp()).dump();
    const QString revision = w.document()->revisionToken(), selection = roll->selectionText();

    // Connected.
    QVERIFY2(tabToRetry(), qPrintable(QApplication::focusWidget()->objectName()));
    QTest::keyClick(retry, Qt::Key_Space);
    QCOMPARE(QApplication::focusWidget(), roll);
    QTRY_VERIFY2(status().endsWith(back), qPrintable(status()));
    QVERIFY2(status().startsWith("AI connected"), qPrintable(status()));
    QVERIFY(retry->isHidden());
    QCOMPARE(lines(), 1);

    // Failed again: the whole failure text comes first and keeps its urgent announcement.
    fail(ProviderKind::LocalCompatible);
    ok = false;
    QVERIFY(tabToRetry());
    QTest::keyClick(retry, Qt::Key_Space);
    QCOMPARE(QApplication::focusWidget(), roll);
    QTRY_COMPARE(lines(), 2);
    QVERIFY(!retry->isHidden());
    const auto& history = w.alertCenter()->history();
    QCOMPARE(history[history.size() - 2].level, AlertLevel::Assertive);
    QCOMPARE(history.back().level, AlertLevel::Polite);
    QCOMPARE(status(), history[history.size() - 2].text + " " + back);

    // With the pointer.
    QTest::mouseClick(retry, Qt::LeftButton);
    QCOMPARE(QApplication::focusWidget(), roll);
    QTRY_COMPARE(lines(), 3);

    // The person moves on while the check runs: the focus stays there and no line comes.
    go = false;
    QVERIFY(tabToRetry());
    QTest::keyClick(retry, Qt::Key_Space);
    w.trackPanel()->setFocus();
    go = true;
    QTRY_VERIFY(!retry->isHidden());
    QVERIFY(w.trackPanel()->hasFocus());
    QCOMPARE(lines(), 3);

    // From the track panel: back there, named by its accessible name.
    QTest::mouseClick(retry, Qt::LeftButton);
    QVERIFY(w.trackPanel()->hasFocus());
    QTRY_COMPARE(lines(), 4);
    QVERIFY2(status().endsWith("Back to editing: " + w.trackPanel()->accessibleName()), qPrintable(status()));

    // A newer message stays; the line is only announced.
    roll->setFocus();
    go = false;
    QTest::mouseClick(retry, Qt::LeftButton);
    w.statusBar()->showMessage("Song saved.");
    go = true;
    QTRY_COMPARE(lines(), 5);
    QCOMPARE(status(), QString("Song saved."));

    // The editor is hidden while the check runs: no line, and the focus is not on a hidden control.
    go = false;
    QTest::mouseClick(retry, Qt::LeftButton);
    roll->hide();
    go = true;
    QTRY_VERIFY(!retry->isHidden());
    QCOMPARE(lines(), 5);
    QVERIFY(!QApplication::focusWidget() || QApplication::focusWidget()->isVisible());
    roll->show();

    // A provider without a check: the line comes at once.
    wiring->setClaudeChecker({});
    wiring->setClaudeCheckerSource({});
    fail(ProviderKind::Claude);
    roll->setFocus();
    const int checks = wiring->checksStarted();
    QTest::mouseClick(retry, Qt::LeftButton);
    QCOMPARE(QApplication::focusWidget(), roll);
    // The alert list keeps only the newest 20, so the sixth line is looked for at its end, once.
    QCOMPARE(history.back().text, back);
    QVERIFY(!history[history.size() - 2].text.startsWith("Back to editing: "));
    QVERIFY2(status().endsWith(back), qPrintable(status()));
    QCOMPARE(wiring->checksStarted(), checks);

    // Nothing was edited.
    QCOMPARE(toJson(w.document()->comp()).dump(), before);
    QCOMPARE(w.document()->revisionToken(), revision);
    QCOMPARE(roll->selectionText(), selection);
}

MG_QTEST_MAIN(test_ai_connection_wiring, TestAiConnectionWiring)
#include "test_ai_connection_wiring.moc"
