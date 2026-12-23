// MG-4227 layer 2 (US2, FR-005): every provider chain the studio builds asks the person's current network settings before
// each request (MG-2335's live source), so a chain held from before Offline was chosen refuses its next request even when no
// signal told the window about the change (a second window, an older window, a file written elsewhere).
// The provider is a MOCK loopback server on a random port (never a real model, never LM Studio's port); no key is stored.
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "../support/mock_http_server.h"
#include "ai_connection.h"
#include "mainwindow.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/localserver.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/providersettings.h"

using namespace mg;
using namespace mg::gui;
using mgtest::MockHttpServer;

namespace {
QByteArray chatReply(const QByteArray& text) {
    return "{\"id\":\"c1\",\"model\":\"served\",\"choices\":[{\"index\":0,\"message\":{\"role\":\"assistant\",\"content\":\"" + text +
           "\"},\"finish_reason\":\"stop\"}]}";
}
void storeSettings(const QString& file, int port, qt::NetworkMode mode) {
    QSettings s(file, QSettings::IniFormat);
    qt::ProviderSettings ps;
    ps.provider = qt::ProviderChoice::LocalCompatible;
    ps.localEndpoint = QStringLiteral("http://127.0.0.1:%1/v1").arg(port);
    ps.localModel = QStringLiteral("test/mock-local");
    qt::saveProviderSettings(s, ps);
    qt::NetworkSettings n;
    n.mode = mode;
    qt::saveNetworkSettings(s, n);
    s.sync();
}
void storeMode(const QString& file, qt::NetworkMode mode) {  // the settings file written with no signal to this window
    QSettings s(file, QSettings::IniFormat);
    qt::NetworkSettings n = qt::loadNetworkSettings(s);
    n.mode = mode;
    qt::saveNetworkSettings(s, n);
    s.sync();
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
    o.workspaceDir = d.filePath("live.mgworkspace");
    return o;
}
// MG-4227 FR-008: once the MOCK server holds the request, Offline is written to the file (no signal to the window).
// The timer runs inside the call's own wait, on this thread, like a second window writing the settings.
void offlineOnceHeld(QObject* owner, MockHttpServer& lm, const QString& file, bool& written) {
    auto* t = new QTimer(owner);
    QObject::connect(t, &QTimer::timeout, owner, [t, &lm, file, &written] {
        if (written || lm.requests.isEmpty()) return;
        storeMode(file, qt::NetworkMode::Offline);
        written = true;
        t->stop();
    });
    t->start(20);
}
ai::StructuredRequest request() {
    ai::StructuredRequest r;
    r.model = "test/mock-local";
    r.system = "system";
    r.turns = {{"user", "make the chorus brighter"}};
    r.maxTokens = 64;
    return r;
}
}  // namespace

class TestStudioChainLiveNetwork : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { qputenv("MG_NO_LIVE_CALLS", "1"); }

    // US2 scenario 1, SC-004: a held chain built while Local only; Offline written to the file with no signal; the next request
    // is refused net.offline and the MOCK server sees no connection.
    void heldChainRefusedAfterOffline() {
        QTemporaryDir d;
        MockHttpServer lm;  // MOCK loopback server
        lm.body = chatReply("mock reply");
        storeSettings(d.filePath("settings.ini"), int(lm.server.serverPort()), qt::NetworkMode::LocalOnly);
        MainWindow w(opts(d));
        StudioAiConnection* conn = findStudioAiConnection(&w);
        QVERIFY(conn);
        const auto r = conn->route(qt::ProviderEntryPoint::StudioComposeClaude);
        QVERIFY2(r.provider, qPrintable(r.unavailable));
        storeMode(d.filePath("settings.ini"), qt::NetworkMode::Offline);
        const auto out = r.provider->send(request());
        QVERIFY(!out.ok);
        QCOMPARE(QString::fromStdString(out.failure.code), QString("net.offline"));
        QCOMPARE(lm.connections, 0);
    }

    // US2 scenario 2: the settings unchanged; the same held chain still reaches the MOCK server (old behaviour kept).
    void heldChainSendsWhenUnchanged() {
        QTemporaryDir d;
        MockHttpServer lm;
        lm.body = chatReply("mock reply");
        storeSettings(d.filePath("settings.ini"), int(lm.server.serverPort()), qt::NetworkMode::LocalOnly);
        MainWindow w(opts(d));
        StudioAiConnection* conn = findStudioAiConnection(&w);
        QVERIFY(conn);
        const auto r = conn->route(qt::ProviderEntryPoint::StudioComposeClaude);
        QVERIFY2(r.provider, qPrintable(r.unavailable));
        const auto out = r.provider->send(request());
        QVERIFY2(out.ok, out.failure.message.c_str());
        QCOMPARE(lm.connections, 1);
    }

    // FR-008 (chat, the HTTPS and compatible transport): a request the MOCK server holds and never answers is stopped once
    // Offline is written, well before the call's own time limit, one connection only (nothing resent). The body had already
    // left, so the stop is reported as possibly charged (net.uncertain_delivery, naming net.offline), never as not sent.
    void runningCallStoppedByOffline() {
        QTemporaryDir d;
        MockHttpServer lm;
        lm.silent = true;  // accepts and never answers
        const QString file = d.filePath("settings.ini");
        storeSettings(file, int(lm.server.serverPort()), qt::NetworkMode::LocalOnly);
        MainWindow w(opts(d));
        StudioAiConnection* conn = findStudioAiConnection(&w);
        QVERIFY(conn);
        const auto r = conn->route(qt::ProviderEntryPoint::StudioComposeClaude);
        QVERIFY2(r.provider, qPrintable(r.unavailable));
        bool written = false;
        offlineOnceHeld(this, lm, file, written);
        QElapsedTimer t;
        t.start();
        const auto out = r.provider->send(request());
        QVERIFY(written);
        QVERIFY(!out.ok);
        QCOMPARE(QString::fromStdString(out.failure.code), QString("net.uncertain_delivery"));
        QVERIFY2(QString::fromStdString(out.failure.message).contains("net.offline"), out.failure.message.c_str());
        QVERIFY2(t.elapsed() < 10000, "the running call was not stopped; it waited for its own limit");
        QCOMPARE(lm.connections, 1);
        QCOMPARE(lm.requests.size(), 1);
    }

    // FR-008 (the plain local path: model listing and detection): the held listing is stopped the same way.
    void runningListingStoppedByOffline() {
        QTemporaryDir d;
        MockHttpServer lm;
        lm.silent = true;
        const QString file = d.filePath("settings.ini");
        storeSettings(file, int(lm.server.serverPort()), qt::NetworkMode::LocalOnly);
        qt::LlmEndpointConfig c;
        c.baseUrl = lm.url("/v1");
        c.network.mode = qt::NetworkMode::LocalOnly;
        c.liveNetwork = qt::perUserNetworkSettingsSource(file);
        bool written = false;
        offlineOnceHeld(this, lm, file, written);
        std::atomic<bool> cancel{false};
        const auto list = qt::listCompatibleModels(c, cancel);
        QVERIFY(written);
        QVERIFY(!list.ok);
        QCOMPARE(QString::fromStdString(list.failure.code), QString("net.offline"));
        QCOMPARE(lm.connections, 1);
    }

    // Lead decision 23-12: settings that cannot be read while the call runs stop it (unknown is never "allowed").
    void runningListingStoppedWhenSettingsUnreadable() {
        MockHttpServer lm;
        lm.silent = true;
        qt::LlmEndpointConfig c;
        c.baseUrl = lm.url("/v1");
        c.network.mode = qt::NetworkMode::LocalOnly;
        const qt::NetworkSettings localOnly = c.network;
        c.liveNetwork = [&lm, localOnly]() -> std::optional<qt::NetworkSettings> {
            if (lm.requests.isEmpty()) return localOnly;  // readable at the start
            return std::nullopt;                          // then the settings cannot be read
        };
        std::atomic<bool> cancel{false};
        QElapsedTimer t;
        t.start();
        const auto list = qt::listCompatibleModels(c, cancel);
        QVERIFY(!list.ok);
        QCOMPARE(QString::fromStdString(list.failure.code), QString("net.offline"));
        QVERIFY(t.elapsed() < 10000);
        QCOMPARE(lm.connections, 1);
    }

    // The time between the first check and the connection (a name lookup can take seconds): Offline written while the name is
    // looked up refuses the request before any connection, for a chat request and for a model listing.
    void offlineDuringTheNameLookup() {
        for (const QByteArray method : {QByteArray("POST"), QByteArray("GET")}) {
            QTemporaryDir d;
            MockHttpServer lm;
            lm.body = chatReply("mock reply");
            const QString file = d.filePath("settings.ini");
            storeSettings(file, int(lm.server.serverPort()), qt::NetworkMode::LocalOnly);
            int lookups = 0;
            bool goOffline = true;
            qt::GuardedHttpRequest hr;
            hr.url = QStringLiteral("http://localhost:%1/v1/models").arg(lm.server.serverPort());
            hr.method = method;
            hr.body = "{}";
            hr.timeoutMs = 10000;
            hr.network.mode = qt::NetworkMode::LocalOnly;
            hr.liveNetwork = qt::perUserNetworkSettingsSource(file);
            hr.resolver = [&](const QString&) {
                ++lookups;
                if (goOffline) storeMode(file, qt::NetworkMode::Offline);
                return QList<QHostAddress>{QHostAddress(QStringLiteral("127.0.0.1"))};
            };
            std::atomic<bool> cancel{false};
            const auto out = qt::guardedPostJson(hr, cancel);
            QCOMPARE(lookups, 1);
            QVERIFY(!out.decision.allowed);
            QCOMPARE(out.decision.code, QString("net.offline"));
            const auto f = qt::transportFailure(out);
            QVERIFY(f && f->code == "net.offline");
            QCOMPARE(lm.connections, 0);
            // The same request with unchanged settings reaches the MOCK server.
            storeMode(file, qt::NetworkMode::LocalOnly);
            goOffline = false;
            const auto sent = qt::guardedPostJson(hr, cancel);
            QVERIFY2(sent.decision.allowed, qPrintable(sent.decision.reason));
            QCOMPARE(lm.connections, 1);
        }
    }

    // FR-008, unchanged settings: an answer that takes longer than one reading of the settings (700 ms) still arrives.
    void runningCallKeepsGoingWhenUnchanged() {
        QTemporaryDir d;
        MockHttpServer lm;
        lm.chunks = {chatReply("slow mock reply")};
        lm.chunkIntervalMs = 700;
        storeSettings(d.filePath("settings.ini"), int(lm.server.serverPort()), qt::NetworkMode::LocalOnly);
        MainWindow w(opts(d));
        StudioAiConnection* conn = findStudioAiConnection(&w);
        QVERIFY(conn);
        const auto r = conn->route(qt::ProviderEntryPoint::StudioComposeClaude);
        QVERIFY2(r.provider, qPrintable(r.unavailable));
        const auto out = r.provider->send(request());
        QVERIFY2(out.ok, out.failure.message.c_str());
        QCOMPARE(lm.connections, 1);
    }
};

MG_QTEST_MAIN(test_studio_chain_live_network, TestStudioChainLiveNetwork)
#include "test_studio_chain_live_network.moc"
