// MG-2334 (R8-061, extends MG-139): consent for a model server on another computer of the local network says so (and
// that http travels unencrypted), asks again under the new text version, and a request goes only to the address the
// consent was given for. No live model: MG_NO_LIVE_CALLS=1, loopback stand-ins only, private-network addresses are
// refused by the live-call guard before any network object exists.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/lmstudio_log.h"
#include "midigenesis/qt/localserver.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/transport_counters.h"
#include "midigenesis/workspace/consent_store.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
const QString kLan5 = QStringLiteral("http://192.168.77.5:1234/v1");
const QString kLan6 = QStringLiteral("http://192.168.77.6:1234/v1");

ProviderSettings localSettings(const QString& endpoint) {
    ProviderSettings p;
    p.provider = ProviderChoice::LocalCompatible;
    p.localEndpoint = endpoint;
    p.localModel = "lan-model";
    p.limits.maxOutputTokens = 256;
    return p;
}

NetworkSettings lanProfiles() {
    NetworkSettings n;
    n.mode = NetworkMode::LocalOnly;
    n.localProfiles = {{"192.168.77.5", 1234, "studio PC"}, {"192.168.77.6", 1234, "second PC"}};
    return n;
}

LlmEndpointConfig lanConfig(const QString& url, ConsentCheck consent, LoopbackConsent loopback) {
    LlmEndpointConfig c;
    c.baseUrl = url;
    c.model = "lan-model";
    c.timeoutMs = 3000;
    c.maxTokens = 64;
    c.network = lanProfiles();
    c.consent = std::move(consent);
    c.consentPolicy.loopback = loopback;
    return c;
}

StructuredRequest request() {
    StructuredRequest r;
    r.model = "lan-model";
    r.system = "system";
    r.turns = {{"user", "hello"}};
    r.maxTokens = 64;
    return r;
}

GuardedHttpResult post(const QString& url, const QString& checked) {
    GuardedHttpRequest r;
    r.url = url;
    r.network = lanProfiles();
    r.checkedOrigin = checked;
    r.body = "{}";
    const std::atomic<bool> cancel{false};
    return guardedPostJson(r, cancel);
}
}  // namespace

class TestMg2334LocalNetworkConsent : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;
    QString settingsFile() const { return dir_.filePath("settings.ini"); }

private slots:
    void initTestCase() {
        qputenv("MG_NO_LIVE_CALLS", "1");
        QVERIFY(dir_.isValid());
    }

    // ---- US1: the consent says the server is another computer ----
    void lanConsentTexts() {
        const ConsentRequest r = consentRequestFor(localSettings(kLan5));
        QCOMPARE(r.destination, QString("http://192.168.77.5:1234"));
        QVERIFY(r.otherComputer);
        QVERIFY(r.unencrypted);
        QCOMPARE(r.dataCategories, localServerDataCategories());
        QCOMPARE(r.textVersion, mg::ws::kLanConsentTextVersion);
        QCOMPARE(r.textVersion, 3);
        QCOMPARE(r.localServerLogNote, lanServerLogNoteText());
        const QString text = describeConsentRequest(r);
        QVERIFY2(text.contains("Where: another computer on your local network (192.168.77.5:1234)"), qPrintable(text));
        QVERIFY(text.contains("Sent unencrypted over your local network: other devices on it could read it."));
        // No user name or password from a URL reaches the text.
        const QString withCreds = describeConsentRequest(consentRequestFor(localSettings("http://alice:s3cretpw@192.168.77.5:1234/v1")));
        QVERIFY(!withCreds.contains("alice"));
        QVERIFY(!withCreds.contains("s3cretpw"));
        // The consent key is unchanged by the new fields.
        ConsentRequest plain = r;
        plain.otherComputer = false;
        plain.unencrypted = false;
        QCOMPARE(consentKey(plain), consentKey(r));
    }

    void lanTextVersionAsksAgain() {
        ConsentRequest older = consentRequestFor(localSettings(kLan5));
        older.textVersion = 2;  // a number from before this text
        {
            ConsentStore store(settingsFile());
            store.grant(older, ConsentScope::Persistent);
            QCOMPARE(store.grantFor(older), ConsentScope::Persistent);
        }
        ConsentStore fresh(settingsFile());
        QCOMPARE(fresh.grantFor(consentRequestFor(localSettings(kLan5))), ConsentScope::None);
        fresh.revokeAll();
    }

    void lanNeedsConsentEveryPolicy() {
        ConsentStore store(dir_.filePath("empty.ini"));
        const ConsentRequest req = consentRequestFor(localSettings(kLan5));
        for (const auto policy : {LoopbackConsent::Exempt, LoopbackConsent::Require}) {
            const auto before = transportCounters();
            OpenAiCompatibleProvider p(lanConfig(kLan5, consentCheckFor(store, req), policy));
            QCOMPARE(p.send(request()).failure.code, std::string("consent.required"));
            const std::atomic<bool> cancel{false};
            QCOMPARE(listCompatibleModels(lanConfig(kLan5, consentCheckFor(store, req), policy), cancel).failure.code, std::string("consent.required"));
            ClientTool t;
            t.definition = {"look", "look", Json(JsonObject{{"type", Json("object")}}), false};
            t.handler = [](const Json&) { return ToolOutcome{true, "x"}; };
            const auto loop = runToolLoop(p, request(), {t});
            QCOMPARE(loop.failure.code, std::string("consent.required"));
            QCOMPARE(transportCounters().networkObjects, before.networkObjects);
        }
    }

    void loopbackAndClaudeUnchanged() {
        const ConsentRequest loop = consentRequestFor(localSettings("http://127.0.0.1:1234/v1"));
        QVERIFY(!loop.otherComputer);
        QVERIFY(!loop.unencrypted);
        QCOMPARE(loop.textVersion, mg::ws::kLocalConsentTextVersion);
        QCOMPARE(loop.dataCategories, localServerDataCategories());
        QCOMPARE(loop.destination, QString("http://127.0.0.1:1234"));
        QVERIFY(!describeConsentRequest(loop).contains("Where:"));
        ProviderSettings c;
        c.provider = ProviderChoice::Claude;
        c.claudeModel = "claude-test";
        const ConsentRequest claude = consentRequestFor(c);
        QVERIFY(!claude.otherComputer);
        QVERIFY(!claude.unencrypted);
        QCOMPARE(claude.textVersion, mg::ws::kConsentTextVersion);
        QCOMPARE(claude.dataCategories, defaultDataCategories());
        QVERIFY(claude.localServerLogNote.isEmpty());
        QVERIFY(!describeConsentRequest(claude).contains("unencrypted"));
    }

    void publicCompatibleKeepsCloudText() {
        const ConsentRequest r = consentRequestFor(localSettings("https://llm.example.test/v1"));
        QVERIFY(!r.otherComputer);
        QVERIFY(!r.unencrypted);
        QCOMPARE(r.textVersion, mg::ws::kConsentTextVersion);
        QCOMPARE(r.dataCategories, defaultDataCategories());
    }

    // ---- US2: a request goes only to the checked address ----
    void mismatchRefused() {
        const auto before = transportCounters();
        const auto res = post(kLan6 + "/chat/completions", "http://192.168.77.5:1234");
        QCOMPARE(res.decision.code, QString("net.unchecked_destination"));
        QVERIFY(res.decision.reason.contains("192.168.77.6:1234"));
        QVERIFY(res.decision.reason.contains("192.168.77.5:1234"));
        QVERIFY(res.decision.reason.contains("nothing was sent"));
        QCOMPARE(transportCounters().networkObjects, before.networkObjects);
        QVERIFY(!requestLeft(res));
        const auto f = transportFailure(res);
        QVERIFY(f.has_value());
        QCOMPARE(f->kind, FailureKind::PolicyRefused);
    }

    void equalPassesToGuard() {
        const auto before = transportCounters();
        const auto res = post(kLan5 + "/chat/completions", "http://192.168.77.5:1234");
        QCOMPARE(res.decision.code, QString(mg::ai::kLiveRefusedCode));
        QCOMPARE(transportCounters().networkObjects, before.networkObjects);
    }

    void originTable() {
        struct Row {
            const char* a;
            const char* b;
            bool same;
        };
        const Row rows[] = {
            {"http://192.168.77.5:1234", "http://192.168.77.5:1234/v1/chat/completions", true},
            {"http://192.168.77.5:1234", "http://192.168.77.6:1234/v1", false},
            {"http://192.168.77.5:1234", "http://192.168.77.5:1235/v1", false},
            {"http://192.168.77.5:1234", "https://192.168.77.5:1234/v1", false},
            {"http://[fd00::5]:1234", "http://[FD00::5]:1234/v1", true},
            {"http://host.example.test", "http://host.example.test.:80/v1", true},
            {"HTTP://HOST.EXAMPLE.TEST", "http://host.example.test/v1", true},
            {"https://host.example.test", "https://host.example.test:443/x?y", true},
            {"http://192.168.77.5:1234", "http://u:p@192.168.77.5:1234/v1", true},
        };
        for (const auto& row : rows) QVERIFY2(sameOrigin(row.a, row.b) == row.same, row.b);
        QVERIFY(isPrivateLanHost(kLan5));
        QVERIFY(isPrivateLanHost("http://[fd00::5]:1234/v1"));
        QVERIFY(!isPrivateLanHost("http://127.0.0.1:1234/v1"));
        QVERIFY(!isPrivateLanHost("http://lan-box.local:1234/v1"));
        QVERIFY(!isPrivateLanHost("https://8.8.8.8/v1"));
    }

    // SC-003 (amendment 001): each pair goes through the transport itself. Another host, port or scheme is refused before
    // any lookup and network object, in every spelling; a pair that differs in its spelling only gets past the address
    // check, to the live-call guard. The settings allow every address the requests go to.
    void originTableThroughTheTransport() {
        NetworkSettings n;
        n.mode = NetworkMode::ApprovedRemote;
        n.localProfiles = {{"192.168.77.5", 1234, "a"}, {"192.168.77.6", 1234, "b"}, {"192.168.77.5", 1235, "c"}, {"fd00::5", 1234, "d"}};
        n.allowlist = {{"host.example.test", 443, "e", false}, {"host.example.test", 8443, "f", false}};
        struct Row {
            const char* what;
            const char* checked;
            const char* goesTo;
            bool same;
        };
        const Row rows[] = {
            {"host", "http://192.168.77.5:1234", "http://192.168.77.6:1234/v1", false},
            {"port", "http://192.168.77.5:1234", "http://192.168.77.5:1235/v1", false},
            {"scheme", "http://192.168.77.5:1234", "https://192.168.77.5:1234/v1", false},
            {"IPv6 written in full, another last group", "http://[FD00:0:0:0:0:0:0:6]:1234", "http://[fd00::5]:1234/v1", false},
            {"trailing dot, another port", "https://host.example.test.:443", "https://host.example.test:8443/v1", false},
            {"capitals, another scheme", "HTTP://HOST.EXAMPLE.TEST:443", "https://host.example.test/v1", false},
            {"IPv6 written in full", "http://[FD00:0:0:0:0:0:0:5]:1234", "http://[fd00::5]:1234/v1", true},
            {"trailing dot", "https://host.example.test.", "https://host.example.test:443/v1", true},
            {"capitals", "HTTPS://HOST.EXAMPLE.TEST", "https://host.example.test/v1", true},
        };
        for (const auto& row : rows) {
            QVERIFY2(evaluateEndpoint(row.goesTo, n).allowed, row.what);  // the network policy is not what refuses it
            GuardedHttpRequest r;
            r.url = row.goesTo;
            r.network = n;
            r.checkedOrigin = row.checked;
            r.body = "{}";
            const std::atomic<bool> cancel{false};
            const auto before = transportCounters();
            const auto res = guardedPostJson(r, cancel);
            QVERIFY2(res.decision.code == QString(row.same ? mg::ai::kLiveRefusedCode : "net.unchecked_destination"),
                     qPrintable(QString("%1: %2").arg(row.what, res.decision.code)));
            QCOMPARE(transportCounters().networkObjects, before.networkObjects);
            QCOMPARE(transportCounters().hostLookups, before.hostLookups);
            QVERIFY(!requestLeft(res));
        }
    }

    void factoryMismatchRefused() {
        ConsentStore store(dir_.filePath("factory.ini"));
        ProviderChainOptions o;
        o.local = lanConfig(kLan6, [] { return true; }, LoopbackConsent::Exempt);
        o.consentStore = &store;
        o.consentRequest = consentRequestFor(localSettings(kLan5));
        ProviderFactory f;
        int built = 0;
        f.setAdapterBuilder([&built](const AdapterSpec& s) -> std::unique_ptr<ModelProvider> {
            ++built;
            return std::make_unique<OpenAiCompatibleProvider>(*s.local);
        });
        auto chain = f.build(std::move(o));
        QVERIFY(!chain);
        QCOMPARE(chain.error().code, std::string("factory.consent_destination_mismatch"));
        QCOMPARE(built, 0);
    }

    void factorySetsCheckedOrigin() {
        ConsentStore store(dir_.filePath("factory2.ini"));
        ProviderChainOptions o;
        o.local = lanConfig(kLan5, [] { return true; }, LoopbackConsent::Exempt);
        o.consentStore = &store;
        o.consentRequest = consentRequestFor(localSettings(kLan5));
        ProviderFactory f;
        QString seen;
        f.setAdapterBuilder([&seen](const AdapterSpec& s) -> std::unique_ptr<ModelProvider> {
            seen = s.local->checkedOrigin;
            return std::make_unique<OpenAiCompatibleProvider>(*s.local);
        });
        auto chain = f.build(std::move(o));
        QVERIFY2(static_cast<bool>(chain), chain ? "" : chain.error().message.c_str());
        QCOMPARE(seen, QString("http://192.168.77.5:1234"));
    }

    void redirectNeverFollowed() {
        MockHttpServer other;
        MockHttpServer srv;
        srv.status = 307;
        srv.reason = "Temporary Redirect";
        srv.extraHeaders = "Location: " + other.url("/v1/chat/completions").toUtf8() + "\r\n";
        LlmEndpointConfig c;
        c.baseUrl = srv.url();
        c.model = "m";
        c.timeoutMs = 3000;
        c.network.mode = NetworkMode::LocalOnly;
        c.consent = [] { return true; };
        c.checkedOrigin = QString("http://127.0.0.1:%1").arg(srv.port());
        OpenAiCompatibleProvider p(c);
        const auto r = p.send(request());
        QCOMPARE(r.failure.code, std::string("net.redirect"));
        QCOMPARE(srv.connections, 1);
        QCOMPARE(other.connections, 0);
    }

    // SC-005: built the MG-139 way, the AC-1 statements and the AC-2 refusal would fail.
    void revertFails() {
        ConsentRequest old;
        old.destination = "http://192.168.77.5:1234";
        old.dataCategories = defaultDataCategories();
        const QString text = describeConsentRequest(old);
        QVERIFY(!text.contains("another computer"));
        QVERIFY(!text.contains("unencrypted"));
        QVERIFY(old.textVersion != mg::ws::kLanConsentTextVersion);
        const auto res = post(kLan6 + "/chat/completions", QString());
        QVERIFY(res.decision.code != QString("net.unchecked_destination"));
    }
};

MG_QTEST_MAIN(test_mg2334_local_network_consent, TestMg2334LocalNetworkConsent)
#include "test_mg2334_local_network_consent.moc"
