// MG-2580 (extends MG-590, with MG-2299): in a real offscreen Studio 2.0 window the connection status tells a remote
// timeout ("no answer in time") apart from a connection failure ("not reachable"), posts each to the MG-537 alert
// history, and Retry runs one check of the same provider while the provider's transport send count stays unchanged.
// Every provider here is a MOCK (scripted adapter at the factory test seam, injected checkers); nothing is contacted.
// Spec: specs/2580-mg-2580-extends-mg-590-connection-status-and-fallback-privacy-provid.
#include "mg_test_main.h"
#include <QApplication>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>
#include <atomic>
#include <cstdio>

#include "accessible_alerts.h"
#include "ai_connection_wiring.h"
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
StructuredRequest request() {
    StructuredRequest r;
    r.content = mg::ai::SongContent::noSong();
    r.model = "mock-model";
    r.system = "s";
    r.turns = {{"user", "u", {}, {}}};
    r.maxTokens = 8;
    return r;
}
qt::ChainOutcome outcome(ProviderKind kind, FailureKind k) {
    qt::ChainOutcome o;
    o.kind = kind;
    o.model = "claude-mock-model";
    o.finished = true;
    o.failure = makeFailure(k, k == FailureKind::Timeout ? "net.timeout" : "net.unreachable", "scripted");
    return o;
}
}  // namespace

class TestConnectionTimeoutStatus : public QObject {
    Q_OBJECT
private slots:
    void remoteTimeoutIsNotAConnectionFailure();
    void retryChecksWithoutResending();
};

void TestConnectionTimeoutStatus::remoteTimeoutIsNotAConnectionFailure() {
    QTemporaryDir dir;
    MainWindow w(opts(dir));
    auto* wiring = w.findChild<AiConnectionWiring*>("aiConnectionWiring");
    QVERIFY(wiring);
    std::atomic<int> localChecks{0}, claudeChecks{0};
    wiring->setLocalChecker([&] {
        ++localChecks;
        return AiConnectionWiring::CheckResult{};
    });
    wiring->setClaudeChecker([&] {
        ++claudeChecks;
        AiConnectionWiring::CheckResult r;
        r.ok = true;
        r.model = "claude-mock-model";
        return r;
    });
    qt::ChainOutcome start;
    start.kind = ProviderKind::Claude;
    start.model = "claude-mock-model";
    wiring->apply(start);

    const auto before = w.alertCenter()->history().size();
    wiring->apply(outcome(ProviderKind::Claude, FailureKind::Timeout));
    QCOMPARE(wiring->indicator()->text(), QString("AI: error (no answer in time), working offline"));
    QVERIFY(!wiring->indicator()->retryButton()->isHidden());
    QVERIFY(w.alertCenter()->history().size() > before);
    QCOMPARE(w.alertCenter()->history().back().level, AlertLevel::Assertive);
    QVERIFY(w.alertCenter()->history().back().text.contains("did not answer in time"));
    QVERIFY(!w.alertCenter()->history().back().text.contains("could not be reached"));

    // Retry: one check of the same provider (Claude), never the local one.
    QTest::mouseClick(wiring->indicator()->retryButton(), Qt::LeftButton);
    QTRY_COMPARE(wiring->indicator()->text(), QString("AI: connected, Claude, claude-mock-model"));
    QCOMPARE(claudeChecks.load(), 1);
    QCOMPARE(localChecks.load(), 0);

    // A connection failure keeps its own wording.
    wiring->apply(outcome(ProviderKind::Claude, FailureKind::Network));
    QCOMPARE(wiring->indicator()->text(), QString("AI: error (not reachable), working offline"));
    QVERIFY(w.alertCenter()->history().back().text.contains("could not be reached"));
    QVERIFY(!wiring->indicator()->retryButton()->isHidden());
}

void TestConnectionTimeoutStatus::retryChecksWithoutResending() {
    QTemporaryDir dir;
    MainWindow w(opts(dir));
    auto* wiring = w.findChild<AiConnectionWiring*>("aiConnectionWiring");
    QVERIFY(wiring);
    ScriptedModelProvider* adapter = nullptr;  // owned by the chain below
    w.providerFactory().setAdapterBuilder([&adapter](const qt::AdapterSpec&) -> std::unique_ptr<ModelProvider> {
        StructuredResponse timeout;
        timeout.failure = makeFailure(FailureKind::Timeout, "net.timeout", "scripted");
        auto p = std::make_unique<ScriptedModelProvider>("mock-adapter", localCompatibleCapabilities(false),
                                                         std::vector<StructuredResponse>(4, timeout));
        adapter = p.get();
        return p;
    });
    std::atomic<int> localChecks{0}, claudeChecks{0};
    wiring->setLocalChecker([&] {
        ++localChecks;
        AiConnectionWiring::CheckResult r;
        r.ok = true;
        r.model = "mock-model";
        return r;
    });
    wiring->setClaudeChecker([&] {
        ++claudeChecks;
        return AiConnectionWiring::CheckResult{};
    });
    qt::ProviderChainOptions o;
    o.entry = qt::ProviderEntryPoint::Test;
    qt::LlmEndpointConfig c;
    c.baseUrl = "http://127.0.0.1:9/v1";  // never contacted: the adapter is the scripted mock
    c.model = "mock-model";
    c.maxTokens = 64;
    o.local = c;
    auto chain = w.providerFactory().build(std::move(o));
    QVERIFY(chain.ok());
    QVERIFY(adapter);
    (void)chain.value()->send(request());
    QTRY_COMPARE(wiring->indicator()->text(), QString("AI: error (local model slow), working offline"));  // MG-2299 name kept
    const int sendsBefore = adapter->calls();
    QVERIFY(sendsBefore >= 1);
    QTest::mouseClick(wiring->indicator()->retryButton(), Qt::LeftButton);
    QTRY_COMPARE(wiring->indicator()->text(), QString("AI: connected, Local model, mock-model"));
    QCOMPARE(localChecks.load(), 1);
    QCOMPARE(claudeChecks.load(), 0);           // never another provider
    QCOMPARE(wiring->checksStarted(), 1);
    QCOMPARE(adapter->calls(), sendsBefore);     // the failed request was not sent again
    std::printf("sends before Retry %d, after Retry %d, checks %d\n", sendsBefore, adapter->calls(), localChecks.load());
}

MG_QTEST_MAIN(test_connection_timeout_status, TestConnectionTimeoutStatus)
#include "test_connection_timeout_status.moc"
