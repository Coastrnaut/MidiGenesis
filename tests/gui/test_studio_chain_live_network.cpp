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
#include <atomic>
#include <thread>

#include "../support/mock_http_server.h"
#include "ai_connection.h"
#include "mainwindow.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/claude_batch.h"
#include "midigenesis/qt/claude_connect_service.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/localserver.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
#include "panels.h"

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
    r.content = mg::ai::SongContent::noSong();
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
        const auto r = conn->route(qt::ProviderEntryPoint::StudioComposeClaude, QStringLiteral("planning a song"));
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
        const auto r = conn->route(qt::ProviderEntryPoint::StudioComposeClaude, QStringLiteral("planning a song"));
        QVERIFY2(r.provider, qPrintable(r.unavailable));
        const auto out = r.provider->send(request());
        QVERIFY2(out.ok, out.failure.message.c_str());
        QCOMPARE(lm.connections, 1);
    }

    // Ledger AC-1: a tool loop sends each of its requests through the one chain it holds. The first is answered; Offline is stored
    // before the next one, which is refused: the settings are not read once for the whole loop.
    void nextRequestOfALoopRefused() {
        QTemporaryDir d;
        MockHttpServer lm;
        lm.body = chatReply("mock reply");
        storeSettings(d.filePath("settings.ini"), int(lm.server.serverPort()), qt::NetworkMode::LocalOnly);
        MainWindow w(opts(d));
        StudioAiConnection* conn = findStudioAiConnection(&w);
        QVERIFY(conn);
        const auto r = conn->route(qt::ProviderEntryPoint::StudioComposeClaude, QStringLiteral("planning a song"));
        QVERIFY2(r.provider, qPrintable(r.unavailable));
        const auto first = r.provider->send(request());
        QVERIFY2(first.ok, first.failure.message.c_str());
        storeMode(d.filePath("settings.ini"), qt::NetworkMode::Offline);
        const auto next = r.provider->send(request());
        QVERIFY(!next.ok);
        QCOMPARE(QString::fromStdString(next.failure.code), QString("net.offline"));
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
        const auto r = conn->route(qt::ProviderEntryPoint::StudioComposeClaude, QStringLiteral("planning a song"));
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
        // It had been sent (no cost, but true): the person never reads that it was stopped before anything was sent.
        const QString said = QString::fromStdString(list.failure.message);
        QVERIFY2(said.contains("may already have been sent") && !said.contains("before anything was sent"), qPrintable(said));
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
        for (const QByteArray& method : {QByteArray("POST"), QByteArray("GET")}) {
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
        const auto r = conn->route(qt::ProviderEntryPoint::StudioComposeClaude, QStringLiteral("planning a song"));
        QVERIFY2(r.provider, qPrintable(r.unavailable));
        const auto out = r.provider->send(request());
        QVERIFY2(out.ok, out.failure.message.c_str());
        QCOMPARE(lm.connections, 1);
    }

    // FR-008, the window's own way: Offline is picked in this window's Models panel while the request runs. The window also cancels
    // its provider, yet the person reads that Offline stopped the call and that it may be charged, not only "cancelled"; one
    // connection. The same when only a part of the answer had arrived: it is no answer, and it may be charged.
    void runningCallStoppedFromThisWindow() {
        for (const bool partOfAnswer : {false, true}) {
            for (const bool thisWindow : {true, false}) {
                QTemporaryDir d;
                MockHttpServer lm;
                if (partOfAnswer) {
                    lm.chunks = {chatReply("mock reply").left(40)};
                    lm.holdOpenAfterChunks = true;
                } else {
                    lm.silent = true;
                }
                const QString file = d.filePath("settings.ini");
                storeSettings(file, int(lm.server.serverPort()), qt::NetworkMode::LocalOnly);
                MainWindow w(opts(d));
                StudioAiConnection* conn = findStudioAiConnection(&w);
                QVERIFY(conn && w.models());
                const auto r = conn->route(qt::ProviderEntryPoint::StudioComposeClaude, QStringLiteral("planning a song"));
                QVERIFY2(r.provider, qPrintable(r.unavailable));
                bool chosen = false;
                QTimer t;
                connect(&t, &QTimer::timeout, &w, [&] {
                    if (chosen || lm.requests.isEmpty() || (partOfAnswer && lm.chunksWritten == 0)) return;
                    chosen = true;
                    if (thisWindow) w.models()->setNetworkMode(qt::NetworkMode::Offline);
                    else storeMode(file, qt::NetworkMode::Offline);
                });
                t.start(20);
                QElapsedTimer clock;
                clock.start();
                const auto out = r.provider->send(request());
                QVERIFY(chosen);
                QVERIFY(!out.ok);
                const QString said = QString::fromStdString(out.failure.code + ": " + out.failure.message);
                QVERIFY2(out.failure.code == "net.uncertain_delivery", qPrintable(said));
                QVERIFY2(said.contains("net.offline") && said.contains("may be charged"), qPrintable(said));
                QVERIFY2(clock.elapsed() < 10000, "the running call was not stopped");
                QCOMPARE(lm.connections, 1);
            }
        }
    }

    // FR-010, T046: an answer that is complete at the moment Offline is read is the result, for a chat request and for a model
    // listing, when another window stored Offline and when this window's choice also cancelled the call. The call's own look at
    // its cancel request is where the moment is made: the whole answer has arrived, then Offline is stored.
    void completeAnswerKeptOverHttp() {
        for (const QByteArray& method : {QByteArray("POST"), QByteArray("GET")}) {
            for (const bool thisWindow : {false, true}) {
                QTemporaryDir d;
                MockHttpServer lm;
                lm.body = chatReply("complete mock reply");
                const QString file = d.filePath("settings.ini");
                storeSettings(file, int(lm.server.serverPort()), qt::NetworkMode::LocalOnly);
                qt::GuardedHttpRequest hr;
                hr.url = lm.url("/v1/models");
                hr.method = method;
                hr.body = "{}";
                hr.timeoutMs = 10000;
                hr.network.mode = qt::NetworkMode::LocalOnly;
                hr.liveNetwork = qt::perUserNetworkSettingsSource(file);
                bool looking = false, stored = false;
                hr.shouldCancel = [&] {
                    if (looking || stored) return stored && thisWindow;
                    looking = true;
                    QTest::qWait(600);  // the answer arrives in full; the next look at the settings is due
                    looking = false;
                    storeMode(file, qt::NetworkMode::Offline);
                    stored = true;
                    return thisWindow;
                };
                // The server answers only once the first look has begun, so the answer cannot end the call before it.
                lm.chunks = {lm.body};
                lm.chunkIntervalMs = 150;
                std::atomic<bool> cancel{false};
                const auto out = qt::guardedPostJson(hr, cancel);
                const QString what = QString::fromLatin1(method) + (thisWindow ? ", this window" : ", another window");
                QVERIFY2(stored, qPrintable(what));
                QVERIFY2(!out.liveRefusal && !out.cancelled, qPrintable(what + ": the complete answer was reported as stopped"));
                QVERIFY2(!qt::transportFailure(out), qPrintable(what));
                QCOMPARE(out.body, lm.body);
                QCOMPARE(lm.connections, 1);
            }
        }
    }

    // Ledger AC-2: the routes to Claude itself, against the MOCK server: made while the mode allowed them, sent after another window
    // stored Offline: refused net.offline, no connection. Before that each of them reaches the MOCK server once.
    void claudeRoutesRefusedAfterOffline() {
        const char* const ok = R"({"id":"m","type":"message","role":"assistant","model":"m","content":[{"type":"text","text":"mock"}],)"
                               R"("stop_reason":"end_turn","usage":{"input_tokens":4,"output_tokens":2}})";
        for (const char* const route : {"adapter", "batch", "key check"}) {
            QTemporaryDir d;
            MockHttpServer server;
            server.body = ok;
            const QString file = d.filePath("settings.ini");
            storeSettings(file, int(server.server.serverPort()), qt::NetworkMode::LocalOnly);
            const QString base = QStringLiteral("http://127.0.0.1:%1").arg(server.port());
            qt::ClaudeConfig cfg;
            cfg.baseUrl = base;
            cfg.model = QStringLiteral("m");
            cfg.timeoutMs = 5000;
            cfg.network.mode = qt::NetworkMode::LocalOnly;  // how a stand-in on this computer is reached
            cfg.credential = [] { return std::optional<QString>(QStringLiteral("sk-ant-planted-not-a-key")); };
            cfg.consent = [] { return true; };
            cfg.liveNetwork = qt::perUserNetworkSettingsSource(file);
            ai::StructuredRequest req = request();
            req.model = "m";
            qt::ClaudeMessagesProvider adapter(cfg);
            qt::ClaudeBatchRoute batch(cfg);
            qt::ClaudeModelsHttpConfig check;
            check.baseUrl = base;
            check.liveNetwork = qt::offlineStopsSource(file, qt::connectCheckNetwork(base));
            qt::HttpClaudeModelsPort key(check);
            const std::string which = route;
            // The code and message of the refusal; empty when the call was let through.
            const auto call = [&]() -> std::string {
                if (which == "adapter") {
                    const auto r = adapter.send(req);
                    return r.ok ? std::string() : r.failure.code + ": " + r.failure.message;
                }
                if (which == "batch") {
                    const auto r = batch.submit({ai::BatchItem{"one", req}});
                    return r.outcome == ai::BatchSubmitReply::Outcome::Refused ? r.message : std::string();
                }
                const std::atomic<bool> cancel{false};
                const auto r = key.fetchPage("sk-ant-planted-not-a-key", std::string(), cancel);
                return r.failure.kind == ai::FailureKind::None ? std::string() : r.failure.code + ": " + r.failure.message;
            };
            const std::string before = call();
            QVERIFY2(before.empty(), (which + ": " + before).c_str());
            QCOMPARE(server.connections, 1);
            storeMode(file, qt::NetworkMode::Offline);
            const std::string after = call();
            QVERIFY2(after.find("net.offline") != std::string::npos, (which + " was not refused: " + after).c_str());
            QCOMPARE(server.connections, 1);
        }
    }

    // Ledger AC-2, the retry: a chain that may retry waits a rate limit (429) out and sends again; Offline stored during the wait
    // refuses the second try before any connection. Unchanged settings: the second try is sent. The studio's own chains never retry
    // by themselves (MG-585), so the chain is built here by the factory they share, with the same source of the current settings.
    void retryRefusedAfterOffline() {
        for (const bool offline : {false, true}) {
            QTemporaryDir d;
            MockHttpServer lm;
            lm.script = {MockHttpServer::Reply{429, "Too Many Requests", R"({"error":{"message":"slow down","type":"rate_limit_error"}})", "retry-after: 2\r\n"}};
            lm.body = chatReply("mock reply");
            const QString file = d.filePath("settings.ini");
            storeSettings(file, int(lm.server.serverPort()), qt::NetworkMode::LocalOnly);
            qt::ProviderChainOptions o;
            {
                QSettings s(file, QSettings::IniFormat);
                o.local = qt::localConfigFrom(qt::loadProviderSettings(s), qt::loadNetworkSettings(s), [] { return true; });
            }
            o.liveNetwork = qt::perUserNetworkSettingsSource(file);
            o.budget = ai::BudgetLimits{};
            o.budget->maxRateLimitRetries = 1;
            auto chain = qt::ProviderFactory().build(std::move(o));
            QVERIFY2(chain.ok(), chain.ok() ? "" : chain.error().message.c_str());
            ai::StructuredResponse out;
            std::atomic<bool> done{false};
            std::thread sending([&] {  // the wait blocks its thread; the MOCK server answers on this one
                out = chain.value()->send(request());
                done = true;
            });
            const bool first = QTest::qWaitFor([&] { return lm.requests.size() == 1; }, 10000);
            QTest::qWait(500);  // the 429 has arrived; the two seconds of waiting have begun
            if (offline) storeMode(file, qt::NetworkMode::Offline);
            (void)QTest::qWaitFor([&] { return done.load(); }, 20000);
            if (!done) chain.value()->cancel();
            sending.join();
            QVERIFY(first);
            if (offline) {
                QVERIFY(!out.ok);
                QVERIFY2(out.failure.code == "net.offline", (out.failure.code + ": " + out.failure.message).c_str());
                QCOMPARE(lm.connections, 1);
            } else {
                QVERIFY2(out.ok, (out.failure.code + ": " + out.failure.message).c_str());
                QCOMPARE(lm.connections, 2);
            }
        }
    }

    // MG-4307 FR-006, FR-007: Offline is chosen in the Models panel while a chain that may repeat waits a rate limit out, and the
    // cancel that follows ends the wait. The answer names Offline and why it had waited; the server saw one request.
    void offlineDuringTheRetryWait() {
        QTemporaryDir d;
        MockHttpServer lm;
        lm.script = {MockHttpServer::Reply{429, "Too Many Requests", R"({"error":{"message":"slow down","type":"rate_limit_error"}})", "retry-after: 30\r\n"}};
        lm.body = chatReply("mock reply");
        const QString file = d.filePath("settings.ini");
        storeSettings(file, int(lm.server.serverPort()), qt::NetworkMode::LocalOnly);
        MainWindow w(opts(d));
        QVERIFY(w.models());
        qt::ProviderChainOptions o;
        {
            QSettings s(file, QSettings::IniFormat);
            o.local = qt::localConfigFrom(qt::loadProviderSettings(s), qt::loadNetworkSettings(s), [] { return true; });
        }
        o.liveNetwork = qt::perUserNetworkSettingsSource(file);
        o.budget = ai::BudgetLimits{};
        o.budget->maxRateLimitRetries = 1;
        auto chain = qt::ProviderFactory().build(std::move(o));
        QVERIFY2(chain.ok(), chain.ok() ? "" : chain.error().message.c_str());
        ai::StructuredResponse out;
        std::atomic<bool> done{false};
        std::thread sending([&] {
            out = chain.value()->send(request());
            done = true;
        });
        const bool first = QTest::qWaitFor([&] { return lm.requests.size() == 1; }, 10000);
        QTest::qWait(500);  // the 429 has arrived; the 30 seconds of waiting have begun
        QElapsedTimer t;
        t.start();
        w.models()->setNetworkMode(qt::NetworkMode::Offline);
        chain.value()->cancel();
        (void)QTest::qWaitFor([&] { return done.load(); }, 40000);
        sending.join();
        const QString said = QString::fromStdString(out.failure.code + ": " + out.failure.message);
        QVERIFY(first);
        QVERIFY(!out.ok);
        QVERIFY2(t.elapsed() < 10000, "the wait went on");
        QVERIFY2(out.failure.code == "net.offline", qPrintable(said));
        QVERIFY2(said.contains("because of its rate limit") && said.endsWith("nothing more was sent"), qPrintable(said));
        QCOMPARE(lm.requests.size(), 1);
        QCOMPARE(chain.value()->budgetLedger().totals().requestsSent, 1);
    }

    // MG-4307 FR-007: the studio's own connection repeats nothing by itself: "too many requests" is the answer, one request.
    void studioStillRepeatsNothing() {
        QTemporaryDir d;
        MockHttpServer lm;
        lm.script = {MockHttpServer::Reply{429, "Too Many Requests", R"({"error":{"message":"slow down","type":"rate_limit_error"}})", "retry-after: 0\r\n"}};
        lm.body = chatReply("mock reply");
        storeSettings(d.filePath("settings.ini"), int(lm.server.serverPort()), qt::NetworkMode::LocalOnly);
        MainWindow w(opts(d));
        StudioAiConnection* conn = findStudioAiConnection(&w);
        QVERIFY(conn);
        const auto r = conn->route(qt::ProviderEntryPoint::StudioComposeClaude, QStringLiteral("planning a song"));
        QVERIFY2(r.provider, qPrintable(r.unavailable));
        const auto out = r.provider->send(request());
        QVERIFY(!out.ok);
        QVERIFY2(out.failure.kind == ai::FailureKind::RateLimited, out.failure.message.c_str());
        QCOMPARE(lm.requests.size(), 1);
    }
};

MG_QTEST_MAIN(test_studio_chain_live_network, TestStudioChainLiveNetwork)
#include "test_studio_chain_live_network.moc"
