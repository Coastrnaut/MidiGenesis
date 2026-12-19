// MG-1358 (backlog.cap_0072.ac01): every host a provider request involves is judged by the network policy. A redirect is
// never followed; its target is judged with the same rules and named in the refusal (outside the allowlist, a relay
// host, or allowed but still not followed). Public relay and tunnel hosts are refused in every mode, wherever they sit in
// the allowlist. Fake servers on 127.0.0.1 only; the remote and relay names below are never resolved or contacted.
#include "mg_test_main.h"
#include <QtTest>

#include "../support/mock_http_server.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/netpolicy.h"

using namespace mg;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
NetworkSettings approvedRemote() {
    NetworkSettings s;
    s.mode = NetworkMode::ApprovedRemote;
    // A normal provider first, a relay host the person added second (it must still be refused).
    s.allowlist = {{"api.anthropic.com", 443, "Anthropic", true}, {"team.ngrok.io", 443, "tunnel", false}, {"notngrok.io", 443, "look-alike", false}};
    return s;
}
GuardedHttpRequest postTo(const MockHttpServer& srv) {
    GuardedHttpRequest r;
    r.url = srv.url("/v1/messages");
    r.network = approvedRemote();
    r.body = R"({"fake":"request"})";
    r.timeoutMs = 3000;
    r.resolver = [](const QString&) { return QList<QHostAddress>{}; };  // never used for loopback; nothing resolved
    return r;
}
}  // namespace

class TestRedirectAllowlist : public QObject {
    Q_OBJECT
private slots:
    void redirectTargetsAreJudgedAndNamed() {
        MockHttpServer first;
        MockHttpServer other;  // an allowed (loopback) target: still never contacted
        other.body = "{}";
        struct Case {
            QByteArray location;
            QString host;
            QString code;  // empty: allowed by the policy
        };
        const std::vector<Case> cases = {
            {"https://collector.example.net/v1/messages", "collector.example.net", "net.not_allowlisted"},
            {"https://team.ngrok.io/v1/messages", "team.ngrok.io", "net.relay_endpoint"},
            {"https://EVIL.trycloudflare.com./v1", "evil.trycloudflare.com", "net.relay_endpoint"},
            {other.url("/v1/messages").toUtf8(), "127.0.0.1", ""},
            {"/v2/messages", "127.0.0.1", ""},  // relative: resolved against the request
            {"http://[::1/broken", "", "net.bad_url"},
        };
        std::atomic<bool> cancel{false};
        int sent = 0;
        for (const auto& c : cases) {
            for (int status : {301, 302, 307, 308}) {
                first.script = {{status, "Moved", {}, "Location: " + c.location + "\r\n"}};
                const auto res = guardedPostJson(postTo(first), cancel);
                ++sent;
                QCOMPARE(res.status, status);
                QCOMPARE(first.requests.size(), sent);  // one request, never repeated
                QVERIFY2(res.redirectDecision.has_value(), c.location.constData());
                QCOMPARE(res.redirectTarget, c.host);
                QCOMPARE(res.redirectDecision->allowed, c.code.isEmpty());
                if (!c.code.isEmpty()) QCOMPARE(res.redirectDecision->code, c.code);
                const auto f = transportFailure(res);
                QVERIFY(f.has_value());
                QCOMPARE(f->code, std::string("net.redirect"));
                const std::string shown = f->message;
                QVERIFY2(shown.find("redirect refused") != std::string::npos, shown.c_str());
                if (!c.host.isEmpty()) QVERIFY2(shown.find(c.host.toStdString()) != std::string::npos, shown.c_str());
                QVERIFY2(shown.find(c.code.isEmpty() ? std::string("allowed by the network policy") : c.code.toStdString()) != std::string::npos,
                         shown.c_str());
                QVERIFY(shown.find("fake") == std::string::npos);  // never the request body
            }
        }
        QTest::qWait(100);
        QCOMPARE(other.connections, 0);
        // A redirect without a Location is refused as before, with no target.
        first.script = {{302, "Found", {}, {}}};
        const auto bare = guardedPostJson(postTo(first), cancel);
        QVERIFY(!bare.redirectDecision.has_value());
        QVERIFY(bare.redirectTarget.isEmpty());
        QCOMPARE(transportFailure(bare)->code, std::string("net.redirect"));
        // Answers that are not redirects carry no target.
        first.script = {{200, "OK", "{}", "Location: https://collector.example.net/\r\n"}};
        const auto ok = guardedPostJson(postTo(first), cancel);
        QCOMPARE(ok.status, 200);
        QVERIFY(!ok.redirectDecision.has_value());
    }

    void relayEndpointsAreNeverAllowed() {
        const NetworkSettings remote = approvedRemote();
        for (const char* url : {"https://team.ngrok.io/v1", "https://TEAM.NGROK.IO./v1", "https://a.b.team.ngrok.io/v1", "https://x.ngrok-free.app/v1",
                                "https://quick.trycloudflare.com/v1", "https://abc.loca.lt/v1", "https://box.tail1234.ts.net/v1",
                                "http://localhost.run/v1", "https://abc.lhr.life/v1"}) {
            const auto d = evaluateEndpoint(url, remote);
            QVERIFY2(!d.allowed, url);
            QCOMPARE(d.code, QString("net.relay_endpoint"));
            QVERIFY2(!d.reason.isEmpty(), url);
            NetworkSettings local = remote;
            local.mode = NetworkMode::LocalOnly;
            QCOMPARE(evaluateEndpoint(url, local).code, QString("net.relay_endpoint"));
        }
        // The normal provider first in the same allowlist stays allowed; a look-alike without a dot boundary is judged by
        // the allowlist as before.
        QCOMPARE(evaluateEndpoint("https://api.anthropic.com/v1/messages", remote).code, QString("net.ok_allowlisted"));
        QCOMPARE(evaluateEndpoint("https://notngrok.io/v1", remote).code, QString("net.ok_allowlisted"));
        QCOMPARE(evaluateEndpoint("https://other.example.org/v1", remote).code, QString("net.not_allowlisted"));
        // Loopback stays loopback; the saved allowlist itself is not edited.
        QCOMPARE(evaluateEndpoint("http://127.0.0.1:1234/v1", remote).code, QString("net.ok_loopback"));
        QCOMPARE(remote.allowlist.size(), std::size_t(3));
    }

    // A relay endpoint configured as the provider is refused before anything is sent.
    void relayProviderSendsNothing() {
        GuardedHttpRequest r;
        r.url = "https://team.ngrok.io/v1/messages";
        r.network = approvedRemote();
        int lookups = 0;
        r.resolver = [&](const QString&) { ++lookups; return QList<QHostAddress>{QHostAddress("127.0.0.1")}; };
        std::atomic<bool> cancel{false};
        const auto res = guardedPostJson(r, cancel);
        QVERIFY(!res.decision.allowed);
        QCOMPARE(res.decision.code, QString("net.relay_endpoint"));
        QCOMPARE(lookups, 0);
        QVERIFY(!requestLeft(res));
    }
};

MG_QTEST_MAIN(test_redirect_allowlist, TestRedirectAllowlist)
#include "test_redirect_allowlist.moc"
