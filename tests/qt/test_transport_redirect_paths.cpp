// MG-3303 (full-review residual near MG-660): every transport path of the guarded transport refuses a redirect and a
// relay host. Paths: the plain local GET (one connection attempt, used to list and detect local models), the POST and
// the streaming POST. For each path and each of 301/302/307/308, the first fake server answers with a Location that
// points at a second fake server: the request ends with net.redirect, the first server saw exactly one request and the
// second none (never followed, never resent). A relay host (team.ngrok.io, x.ngrok-free.app) on each path is refused
// before any lookup or connection. Fake servers on 127.0.0.1 only; the relay names are never resolved or contacted.
// Which files may create network objects at all is the census governance.network_census.
#include "mg_test_main.h"
#include <QtTest>

#include "../support/mock_http_server.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/netpolicy.h"

using namespace mg;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
enum class Path { Get, Post, Stream };
const char* pathName(Path p) { return p == Path::Get ? "get" : p == Path::Post ? "post" : "stream"; }

NetworkSettings remoteWithRelay() {
    NetworkSettings s;
    s.mode = NetworkMode::ApprovedRemote;
    s.allowlist = {{"api.anthropic.com", 443, "Anthropic", true}, {"team.ngrok.io", 443, "tunnel", false},
                   {"x.ngrok-free.app", 80, "tunnel", false}};
    return s;
}

GuardedHttpRequest request(Path p, const QString& url, int* chunks, int* lookups) {
    GuardedHttpRequest r;
    r.url = url;
    r.network = remoteWithRelay();
    r.timeoutMs = 3000;
    r.resolver = [lookups](const QString&) {
        ++*lookups;
        return QList<QHostAddress>{QHostAddress("127.0.0.1")};
    };
    if (p == Path::Get) {
        r.method = "GET";
    } else {
        r.body = R"({"fake":"request"})";
        if (p == Path::Stream) r.onChunk = [chunks](const QByteArray&) { ++*chunks; return true; };
    }
    return r;
}
}  // namespace

class TestTransportRedirectPaths : public QObject {
    Q_OBJECT
private slots:
    void redirectRefusedOnEveryPath() {
        std::atomic<bool> cancel{false};
        for (Path p : {Path::Get, Path::Post, Path::Stream}) {
            MockHttpServer first;
            MockHttpServer target;  // allowed by the policy (loopback), and still never contacted
            target.body = "{}";
            int chunks = 0, lookups = 0, sent = 0;
            for (int status : {301, 302, 307, 308}) {
                first.script = {{status, "Moved", {}, "Location: " + target.url(p == Path::Get ? "/v1/models" : "/v1/messages").toUtf8() + "\r\n"}};
                const auto res = guardedPostJson(request(p, first.url(p == Path::Get ? "/v1/models" : "/v1/messages"), &chunks, &lookups), cancel);
                ++sent;
                const QByteArray what = QByteArray(pathName(p)) + " " + QByteArray::number(status);
                QVERIFY2(res.decision.allowed, what.constData());
                QCOMPARE(res.status, status);
                const auto f = transportFailure(res);
                QVERIFY2(f.has_value(), what.constData());
                QCOMPARE(f->code, std::string("net.redirect"));
                QVERIFY2(f->message.find("redirects are never followed") != std::string::npos, f->message.c_str());
                QVERIFY2(res.redirectDecision.has_value() && res.redirectDecision->allowed, what.constData());
                QCOMPARE(first.requests.size(), sent);  // one request per send, never repeated
            }
            QTest::qWait(100);
            QCOMPARE(target.connections, 0);
            QCOMPARE(chunks, 0);   // a redirect body is never handed to the stream reader
            QCOMPARE(lookups, 0);  // loopback literal: nothing resolved
        }
    }

    void relayRefusedOnEveryPath() {
        std::atomic<bool> cancel{false};
        MockHttpServer local;  // would see any connection the relay check let through via the counting resolver
        for (Path p : {Path::Get, Path::Post, Path::Stream}) {
            for (const char* url : {"https://team.ngrok.io/v1/messages", "http://x.ngrok-free.app/v1/models"}) {
                int chunks = 0, lookups = 0;
                const auto res = guardedPostJson(request(p, url, &chunks, &lookups), cancel);
                const QByteArray what = QByteArray(pathName(p)) + " " + url;
                QVERIFY2(!res.decision.allowed, what.constData());
                QCOMPARE(res.decision.code, QString("net.relay_endpoint"));
                QCOMPARE(lookups, 0);
                QCOMPARE(chunks, 0);
                QVERIFY2(!requestLeft(res), what.constData());
                QCOMPARE(res.status, 0);
            }
        }
        QTest::qWait(50);
        QCOMPARE(local.connections, 0);
    }
};

MG_QTEST_MAIN(test_transport_redirect_paths, TestTransportRedirectPaths)
#include "test_transport_redirect_paths.moc"
