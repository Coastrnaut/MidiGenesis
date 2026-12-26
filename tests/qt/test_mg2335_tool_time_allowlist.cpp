// MG-2335 (R8-062, extends MG-139): the destination allowlist is judged at send time, in every round of a tool loop.
// The settings the work started with are judged first (a wider live setting never widens a running session); then the
// person's current settings. A loopback stand-in on 127.0.0.1 counts its connections; every other name is answered by
// a planted resolver (an empty list) or refused before any lookup, so no live model and no system lookup are reached.
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>
#include <atomic>
#include <memory>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/transport_counters.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
const QString kSuffix = QStringLiteral(" (network settings changed after the work started)");

NetworkSettings localOnly() {
    NetworkSettings n;
    n.mode = NetworkMode::LocalOnly;
    return n;
}

NetworkSettings remoteWith(const QString& host, int port = 443) {
    NetworkSettings n;
    n.mode = NetworkMode::ApprovedRemote;
    n.allowlist = {{host, port, "test provider", false}};
    return n;
}

// A planted live source: the test changes `value` between rounds; `calls` counts every read (FR-011).
struct PlantedLive {
    std::optional<NetworkSettings> value;
    int calls = 0;
};
NetworkSettingsSource sourceOf(const std::shared_ptr<PlantedLive>& p) {
    return [p]() -> std::optional<NetworkSettings> {
        ++p->calls;
        return p->value;
    };
}

// A planted resolver that records its calls and resolves nothing.
struct PlantedResolver {
    int calls = 0;
};
HostResolver resolverOf(const std::shared_ptr<PlantedResolver>& p) {
    return [p](const QString&) {
        ++p->calls;
        return QList<QHostAddress>{};
    };
}

LlmEndpointConfig cfgFor(const QString& url, const NetworkSettings& setup) {
    LlmEndpointConfig c;
    c.baseUrl = url;
    c.model = "local-test-model";
    c.timeoutMs = 3000;
    c.maxTokens = 64;
    c.network = setup;
    c.consent = [] { return true; };
    return c;
}

QByteArray toolCallReply() {
    QJsonObject fn{{"name", "look"}, {"arguments", "{}"}};
    QJsonObject call{{"id", "call_1"}, {"type", "function"}, {"function", fn}};
    QJsonObject msg{{"role", "assistant"}, {"content", QJsonValue::Null}, {"tool_calls", QJsonArray{call}}};
    QJsonObject choice{{"index", 0}, {"message", msg}, {"finish_reason", "tool_calls"}};
    return QJsonDocument(QJsonObject{{"id", "c1"}, {"model", "served"}, {"choices", QJsonArray{choice}}}).toJson(QJsonDocument::Compact);
}

StructuredRequest request() {
    StructuredRequest r;
    r.model = "local-test-model";
    r.system = "system";
    r.turns = {{"user", "hello"}};
    r.content = SongContent::noSong();  // MG-4338
    r.maxTokens = 64;
    return r;
}

// A scripted tool; its handler runs between rounds and may change the live settings.
ClientTool lookTool(std::function<void()> between) {
    JsonObject schema;
    schema["type"] = Json("object");
    schema["properties"] = Json(JsonObject{});
    schema["required"] = Json(JsonArray{});
    schema["additionalProperties"] = Json(false);
    ClientTool t;
    t.definition = {"look", "look at the song", Json(schema), true};
    t.handler = [between](const Json&) {
        if (between) between();
        return ToolOutcome{true, "nothing"};
    };
    return t;
}

GuardedHttpResult judged(const QString& url, const NetworkSettings& setup, const NetworkSettingsSource& live, const HostResolver& resolver = {}) {
    GuardedHttpRequest r;
    r.url = url;
    r.network = setup;
    r.liveNetwork = live;
    r.resolver = resolver;
    r.body = "{}";
    const std::atomic<bool> cancel{false};
    return guardedPostJson(r, cancel);
}
}  // namespace

class TestMg2335ToolTimeAllowlist : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { qputenv("MG_NO_LIVE_CALLS", "1"); }

    // US1: networking switched off after round 1 stops round 2 before the transport.
    void offlineBetweenRounds() {
        MockHttpServer srv;
        srv.body = toolCallReply();
        auto live = std::make_shared<PlantedLive>();
        live->value = localOnly();
        auto cfg = cfgFor(srv.url(), localOnly());
        cfg.liveNetwork = sourceOf(live);
        OpenAiCompatibleProvider p(cfg);
        const auto before = transportCounters();
        QElapsedTimer took;
        took.start();
        const auto res = runToolLoop(p, request(), {lookTool([&] { live->value = NetworkSettings{}; })});
        const auto readsWhileRunning = took.elapsed() / 250;
        QVERIFY(!res.ok);
        QCOMPARE(res.failure.code, std::string("net.offline"));
        QVERIFY2(QString::fromStdString(res.failure.message).endsWith(kSuffix), res.failure.message.c_str());
        QCOMPARE(res.providerCalls, 2);
        QCOMPARE(srv.connections, 1);
        // FR-011: the live settings were read once for every request handed to the transport, and beyond that at most every
        // 250 ms while a request ran (MG-4227; on a busy computer the first one can take that long).
        const auto reads = static_cast<qint64>(live->calls), requests = static_cast<qint64>(transportCounters().attempts - before.attempts);
        QCOMPARE(requests, qint64(2));
        QVERIFY2(reads >= requests && reads <= requests + readsWhileRunning, qPrintable(QStringLiteral("%1 reads").arg(reads)));
        QCOMPARE(transportCounters().networkObjects - before.networkObjects, std::uint64_t(1));
        const auto d = judged(srv.url(), localOnly(), sourceOf(live));
        QVERIFY(!d.decision.allowed);
        QVERIFY(d.decision.toolTime);
    }

    // US1: a host taken off the allowlist after the first request is refused before any lookup.
    void allowlistRemovedBetweenRounds() {
        auto live = std::make_shared<PlantedLive>();
        live->value = remoteWith("api.example.test");
        auto res = std::make_shared<PlantedResolver>();
        const auto setup = remoteWith("api.example.test");
        const auto first = judged("https://api.example.test/v1/chat/completions", setup, sourceOf(live), resolverOf(res));
        QCOMPARE(first.decision.code, QString("net.dns_failed"));
        QCOMPARE(res->calls, 1);
        live->value = remoteWith("other.example.test");
        const auto before = transportCounters();
        const auto second = judged("https://api.example.test/v1/chat/completions", setup, sourceOf(live), resolverOf(res));
        QCOMPARE(second.decision.code, QString("net.not_allowlisted"));
        QVERIFY(second.decision.toolTime);
        QVERIFY(second.decision.reason.endsWith(kSuffix));
        QCOMPARE(res->calls, 1);
        QCOMPARE(transportCounters().networkObjects, before.networkObjects);
    }

    void portChangedBetweenRounds() {
        auto live = std::make_shared<PlantedLive>();
        live->value = remoteWith("api.example.test", 8443);
        auto res = std::make_shared<PlantedResolver>();
        const auto d = judged("https://api.example.test/v1/chat/completions", remoteWith("api.example.test"), sourceOf(live), resolverOf(res));
        QCOMPARE(d.decision.code, QString("net.port"));
        QVERIFY(d.decision.toolTime);
        QVERIFY(d.decision.reason.endsWith(kSuffix));
        QCOMPARE(res->calls, 0);
    }

    void profileRemovedBetweenRounds() {
        NetworkSettings setup = localOnly();
        setup.localProfiles = {{"192.168.77.5", 1234, "studio PC"}};
        auto live = std::make_shared<PlantedLive>();
        live->value = setup;
        const QString url = "http://192.168.77.5:1234/v1/chat/completions";
        const auto first = judged(url, setup, sourceOf(live));
        QVERIFY(first.decision.code != QString("net.local_only"));  // admitted by both; the live-call guard stops it
        live->value = localOnly();
        const auto before = transportCounters();
        const auto second = judged(url, setup, sourceOf(live));
        QCOMPARE(second.decision.code, QString("net.local_only"));
        QVERIFY(second.decision.toolTime);
        QCOMPARE(transportCounters().networkObjects, before.networkObjects);
    }

    void unreadableLiveIsOffline() {
        auto live = std::make_shared<PlantedLive>();  // value nullopt: the settings could not be read
        const auto d = judged("http://127.0.0.1:9/v1/chat/completions", localOnly(), sourceOf(live));
        QCOMPARE(d.decision.code, QString("net.offline"));
        QVERIFY(d.decision.toolTime);
        QVERIFY(d.decision.reason.endsWith(QStringLiteral(" (%1)").arg(networkModeLostText())));  // MG-4379
        QCOMPARE(live->calls, 1);
    }

    // FR-009: no user name or password from a URL appears in a refusal.
    void credentialsNeverInReason() {
        auto live = std::make_shared<PlantedLive>();
        live->value = NetworkSettings{};
        const QString url = "https://alice:s3cretpw@api.example.test/v1";
        const auto d = evaluateAtSendTime(url, remoteWith("api.example.test"), sourceOf(live));
        QVERIFY(!d.allowed);
        QVERIFY(!d.reason.contains("alice"));
        QVERIFY(!d.reason.contains("s3cretpw"));
        const auto t = evaluateAtSendTime("https://api.example.test/v1", remoteWith("api.example.test"), sourceOf(live));
        QVERIFY(t.toolTime);
        QVERIFY(!t.reason.contains("alice") && !t.reason.contains("s3cretpw"));
    }

    // T008: the chain option reaches the transport when the config has no source of its own.
    void chainOptionReachesTransport() {
        MockHttpServer srv;
        srv.body = toolCallReply();
        auto live = std::make_shared<PlantedLive>();
        live->value = NetworkSettings{};
        ProviderChainOptions o;
        o.local = cfgFor(srv.url(), localOnly());
        o.liveNetwork = sourceOf(live);
        ProviderFactory f;
        auto chain = f.build(std::move(o));
        QVERIFY2(static_cast<bool>(chain), chain ? "" : chain.error().message.c_str());
        const auto r = chain.value()->send(request());
        QCOMPARE(r.failure.code, std::string("net.offline"));
        QVERIFY(QString::fromStdString(r.failure.message).endsWith(kSuffix));
        QCOMPARE(live->calls, 1);
        QCOMPARE(srv.connections, 0);
    }

    // T009: inside the resilient chain a tool-time refusal is not resent and no other route is built.
    void noResendNoSwitch() {
        MockHttpServer srv;
        srv.body = toolCallReply();
        auto live = std::make_shared<PlantedLive>();
        live->value = localOnly();
        ProviderChainOptions o;
        o.local = cfgFor(srv.url(), localOnly());
        o.liveNetwork = sourceOf(live);
        BudgetLimits limits;
        limits.maxRateLimitRetries = 2;
        o.budget = limits;
        ProviderFactory f;
        int built = 0;
        f.setAdapterBuilder([&built](const AdapterSpec& s) -> std::unique_ptr<ModelProvider> {
            ++built;
            return std::make_unique<OpenAiCompatibleProvider>(*s.local);
        });
        auto chain = f.build(std::move(o));
        QVERIFY2(static_cast<bool>(chain), chain ? "" : chain.error().message.c_str());
        const auto res = runToolLoop(*chain.value(), request(), {lookTool([&] { live->value = NetworkSettings{}; })});
        QCOMPARE(res.failure.code, std::string("net.offline"));
        QCOMPARE(res.failure.kind, FailureKind::Offline);
        QVERIFY(!isAutoResendable(res.failure.kind));
        QCOMPARE(srv.connections, 1);
        QCOMPARE(built, 1);
    }

    // US2: a wider live setting admits nothing the set-up settings refused.
    void widerLiveAdmitsNothing() {
        auto live = std::make_shared<PlantedLive>();
        live->value = remoteWith("api.example.test");
        auto res = std::make_shared<PlantedResolver>();
        NetworkSettings setup;
        setup.mode = NetworkMode::ApprovedRemote;
        const auto d = judged("https://api.example.test/v1", setup, sourceOf(live), resolverOf(res));
        QCOMPARE(d.decision.code, QString("net.not_allowlisted"));
        QVERIFY(!d.decision.toolTime);
        QVERIFY(!d.decision.reason.endsWith(kSuffix));
        QCOMPARE(res->calls, 0);
        QCOMPARE(live->calls, 0);
    }

    void bothAllowIsOldBehaviour() {
        const auto setup = remoteWith("api.example.test");
        auto live = std::make_shared<PlantedLive>();
        live->value = setup;
        const QString url = "https://api.example.test/v1/messages";
        const auto a = evaluateAtSendTime(url, setup, sourceOf(live));
        const auto b = evaluateEndpoint(url, setup);
        QCOMPARE(a.allowed, b.allowed);
        QCOMPARE(a.code, b.code);
        QCOMPARE(a.reason, b.reason);
        QCOMPARE(a.url, b.url);
        QCOMPARE(a.toolTime, b.toolTime);
        // No source: exactly the MG-139 decision.
        const auto c = evaluateAtSendTime(url, setup, {});
        QCOMPARE(c.code, b.code);
        QCOMPARE(c.reason, b.reason);
    }

    // US3: a redirect in round 2 ends the loop; its target is judged, never resolved or contacted.
    void redirectInRoundTwoEndsLoop() {
        MockHttpServer srv;
        srv.script = {MockHttpServer::Reply{200, "OK", toolCallReply(), {}},
                      MockHttpServer::Reply{307, "Temporary Redirect", {}, "Location: http://127.0.0.1.evil.test/v1/chat/completions\r\n"}};
        auto live = std::make_shared<PlantedLive>();
        live->value = localOnly();
        auto res = std::make_shared<PlantedResolver>();
        auto cfg = cfgFor(srv.url(), localOnly());
        cfg.liveNetwork = sourceOf(live);
        cfg.resolver = resolverOf(res);
        OpenAiCompatibleProvider p(cfg);
        const auto r = runToolLoop(p, request(), {lookTool({})});
        QCOMPARE(r.failure.code, std::string("net.redirect"));
        QVERIFY2(r.failure.message.find("127.0.0.1.evil.test") != std::string::npos, r.failure.message.c_str());
        QVERIFY2(r.failure.message.find("net.local_only") != std::string::npos, r.failure.message.c_str());
        QCOMPARE(srv.connections, 2);
        QCOMPARE(r.providerCalls, 2);
        QCOMPARE(res->calls, 0);
    }

    void lookalikeTableAtToolTime() {
        struct Row {
            const char* url;
            bool allowed;
            const char* code;
        };
        const Row rows[] = {
            {"https://api.example.test.evil.test/v1", false, "net.not_allowlisted"},
            {"https://evil-api.example.test/v1", false, "net.not_allowlisted"},
            {"https://api.example.test./v1", true, "net.ok_allowlisted"},
            {"https://API.EXAMPLE.TEST/v1", true, "net.ok_allowlisted"},
            {"https://api.example.test:8443/v1", false, "net.port"},
            {"https://\xD0\xB0pi.example.test/v1", false, "net.not_allowlisted"},
            {"http://api.example.test/v1", false, "net.scheme"},
            {"https://user:pw@api.example.test/v1", false, "net.userinfo"},
            {"https://10.0.0.5/v1", false, "net.private_address"},
            {"https://0x7f.0.0.1/v1", false, "net.noncanonical_address"},
        };
        const auto setup = remoteWith("api.example.test");
        auto live = std::make_shared<PlantedLive>();
        live->value = setup;
        for (const auto& row : rows) {
            const QString url = QString::fromUtf8(row.url);
            const auto a = evaluateAtSendTime(url, setup, sourceOf(live));
            const auto b = evaluateEndpoint(url, setup);
            QVERIFY2(a.allowed == row.allowed, row.url);
            QVERIFY2(a.code == QString(row.code), qPrintable(url + " -> " + a.code));
            QCOMPARE(a.code, b.code);
            QCOMPARE(a.allowed, b.allowed);
            QVERIFY(!a.toolTime);
        }
    }

    // SC-005: judged the MG-139 way (set-up settings only) round 2 would be admitted, so the offline case depends on
    // the live check.
    void revertIgnoresLive() {
        MockHttpServer srv;
        const QString url = srv.url() + "/chat/completions";
        auto live = std::make_shared<PlantedLive>();
        live->value = NetworkSettings{};
        QVERIFY(evaluateEndpoint(url, localOnly()).allowed);
        const auto withLive = evaluateAtSendTime(url, localOnly(), sourceOf(live));
        QVERIFY(!withLive.allowed);
        QCOMPARE(withLive.code, QString("net.offline"));
    }
};

MG_QTEST_MAIN(test_mg2335_tool_time_allowlist, TestMg2335ToolTimeAllowlist)
#include "test_mg2335_tool_time_allowlist.moc"
