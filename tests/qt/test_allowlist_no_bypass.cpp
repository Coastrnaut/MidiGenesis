// MG-3799 (R8-350, AC-2): an allowed provider host cannot lead anywhere else, on every route that uses the program's
// network function: the Claude and local routes, the key check and the local model list. Stand-in servers on 127.0.0.1
// count the connections they get; the other names below are never looked up or contacted.
#include "mg_test_main.h"
#include <QtTest>
#include <functional>

#include "../support/mock_http_server.h"
#include "midigenesis/qt/claude_connect_service.h"
#include "midigenesis/qt/localserver.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/transport_counters.h"

using namespace mg;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
NetworkSettings loopbackOnly() {
    NetworkSettings n;
    n.mode = NetworkMode::LocalOnly;
    return n;
}

LlmEndpointConfig localConfig(const QString& baseUrl) {
    LlmEndpointConfig c;
    c.baseUrl = baseUrl;
    c.model = "test-model";
    c.timeoutMs = 3000;
    c.network = loopbackOnly();
    c.consent = [] { return true; };
    return c;
}

ai::ProviderFailure sendThroughChain(ProviderChainOptions o) {
    ProviderFactory f;
    auto chain = f.build(std::move(o));
    if (!chain) return ai::makeFailure(ai::FailureKind::InvalidRequest, "test.not_built", chain.error().message);
    ai::StructuredRequest r;
    r.content = mg::ai::SongContent::noSong();
    r.model = "test-model";
    r.turns = {{"user", "hello", {}, {}}};
    r.maxTokens = 16;
    return chain.value()->send(r).failure;
}

struct Route {
    const char* name;
    std::function<ai::ProviderFailure(const MockHttpServer&)> run;
};

std::vector<Route> routes() {
    return {{"claude", [](const MockHttpServer& s) {
                 ClaudeConfig c;
                 c.baseUrl = QString("http://127.0.0.1:%1").arg(s.port());
                 c.model = "test-model";
                 c.timeoutMs = 3000;
                 c.network = loopbackOnly();
                 c.credential = [] { return std::optional<QString>("test-key-not-real-0000"); };
                 c.consent = [] { return true; };
                 ProviderChainOptions o;
                 o.claude = c;
                 return sendThroughChain(std::move(o));
             }},
            {"local", [](const MockHttpServer& s) {
                 ProviderChainOptions o;
                 o.local = localConfig(s.url());
                 return sendThroughChain(std::move(o));
             }},
            {"key check", [](const MockHttpServer& s) {
                 ClaudeModelsHttpConfig c;
                 c.baseUrl = QString("http://127.0.0.1:%1").arg(s.port());
                 c.timeoutMs = 3000;
                 const std::atomic<bool> cancel{false};
                 return HttpClaudeModelsPort(c).fetchPage("test-key-not-real-0000", {}, cancel).failure;
             }},
            {"local model list", [](const MockHttpServer& s) {
                 const std::atomic<bool> cancel{false};
                 return listCompatibleModels(localConfig(s.url()), cancel).failure;
             }}};
}
}  // namespace

class TestAllowlistNoBypass : public QObject {
    Q_OBJECT
private slots:
    // Scenarios 1 and 2, and a redirect without a target or with a broken one.
    void redirectsAreNotFollowedOnAnyRoute() {
        MockHttpServer other;
        other.body = "{}";
        const std::vector<QByteArray> targets = {"Location: " + other.url("/v1/messages").toUtf8() + "\r\n",
                                                 "Location: https://collector.example.net/v1\r\n", "Location: /elsewhere\r\n",
                                                 "Location: http://[::1/broken\r\n", ""};
        for (const auto& route : routes()) {
            for (const auto& target : targets) {
                for (int status : {301, 307}) {
                    MockHttpServer allowed;
                    allowed.script = {{status, "Moved", {}, target}};
                    const auto before = transportCounters();
                    const auto failure = route.run(allowed);
                    const QByteArray what = QByteArray(route.name) + " " + target + QByteArray::fromStdString(failure.code);
                    QVERIFY2(failure.kind != ai::FailureKind::None, what.constData());
                    QVERIFY2(allowed.requests.size() == 1, what.constData());
                    QVERIFY2(transportCounters().hostLookups == before.hostLookups, what.constData());
                }
            }
        }
        QTest::qWait(100);
        QCOMPARE(other.connections, 0);
    }

    // Scenario 3.
    void lookAlikeAddressesAreRefusedBeforeAnyLookup() {
        NetworkSettings net;
        net.mode = NetworkMode::ApprovedRemote;
        net.allowlist = {{"api.anthropic.com", 443, "Anthropic", true}};
        for (const char* url : {"https://api.anthropic.com@collector.example.net/v1", "https://api.anthropic.com.example.net/v1",
                                "https://notapi.anthropic.com/v1", "https://api.anthropic.com:8443/v1", "http://api.anthropic.com/v1"}) {
            GuardedHttpRequest r;
            r.url = url;
            r.network = net;
            r.body = "{}";
            int lookups = 0;
            r.resolver = [&](const QString&) { ++lookups; return QList<QHostAddress>{QHostAddress("127.0.0.1")}; };
            const std::atomic<bool> cancel{false};
            const auto before = transportCounters();
            const auto res = guardedPostJson(r, cancel);
            QVERIFY2(!res.decision.allowed, url);
            QVERIFY2(!requestLeft(res), url);
            QCOMPARE(lookups, 0);
            QCOMPARE(transportCounters().networkObjects, before.networkObjects);
        }
    }

    // Scenario 4: the name is allowed, the address behind it is not a public one.
    void allowedNameWithPrivateAddressIsRefused() {
        for (const char* address : {"10.0.0.5", "192.168.1.20", "169.254.169.254", "127.0.0.1", "::1"}) {
            GuardedHttpRequest r;
            r.url = "https://api.anthropic.com/v1/messages";
            r.network.mode = NetworkMode::ApprovedRemote;
            r.network.allowlist = {{"api.anthropic.com", 443, "Anthropic", true}};
            r.body = "{}";
            r.resolver = [&](const QString&) { return QList<QHostAddress>{QHostAddress(QString(address))}; };
            const std::atomic<bool> cancel{false};
            const auto before = transportCounters();
            const auto res = guardedPostJson(r, cancel);
            QVERIFY2(!res.decision.allowed, address);
            QCOMPARE(transportCounters().networkObjects, before.networkObjects);
        }
    }
};

MG_QTEST_MAIN(test_allowlist_no_bypass, TestAllowlistNoBypass)
#include "test_allowlist_no_bypass.moc"
