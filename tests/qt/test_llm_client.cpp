// MG-062 / MG-063: loopback OpenAI-compatible client tested against an in-test mock HTTP server.
// This verifies protocol handling only (timeouts, cancellation, schema failure, offline fallback); it is not a
// real model run.
#include "mg_test_main.h"
#include <QTcpServer>
#include <QTcpSocket>
#include <QtTest>

#include "midigenesis/qt/llm.h"

using namespace mg;
using namespace mg::qt;

class MockHttpServer : public QObject {
    Q_OBJECT
public:
    QByteArray body;
    int status = 200;
    bool silent = false;  // accept but never answer (timeout test)
    QByteArray extraHeaders;  // e.g. a Location header for redirect tests
    QByteArray lastRequest;
    QTcpServer server;
    MockHttpServer() {
        server.listen(QHostAddress::LocalHost, 0);
        connect(&server, &QTcpServer::newConnection, this, [this] {
            while (auto* s = server.nextPendingConnection()) {
                connect(s, &QTcpSocket::readyRead, this, [this, s] {
                    lastRequest += s->readAll();
                    int hdrEnd = lastRequest.indexOf("\r\n\r\n");
                    if (hdrEnd < 0) return;
                    int cl = 0;
                    for (const auto& line : lastRequest.left(hdrEnd).split('\n'))
                        if (line.toLower().startsWith("content-length:")) cl = line.mid(15).trimmed().toInt();
                    if (lastRequest.size() < hdrEnd + 4 + cl || silent) return;
                    QByteArray resp = "HTTP/1.1 " + QByteArray::number(status) + " OK\r\nContent-Type: application/json\r\nContent-Length: " +
                                      QByteArray::number(body.size()) + "\r\n" + extraHeaders + "Connection: close\r\n\r\n" + body;
                    s->write(resp);
                    s->disconnectFromHost();
                });
            }
        });
    }
    QString url() const { return QString("http://127.0.0.1:%1/v1").arg(server.serverPort()); }
};

namespace {
QByteArray chatReply(const QByteArray& content) {
    QJsonObject msg{{"role", "assistant"}, {"content", QString::fromUtf8(content)}};
    QJsonObject choice{{"index", 0}, {"message", msg}};
    QJsonObject root{{"id", "x"}, {"model", "local-test-model"}, {"choices", QJsonArray{choice}}};
    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}
// MG-139: providers default to Offline; protocol tests opt into local-only networking explicitly.
LlmEndpointConfig local(LlmEndpointConfig c) { c.network.mode = NetworkMode::LocalOnly; return c; }
const char* kPlan = R"({"title":"T","genre":"ambient","tempo":70,"key":{"tonic":0,"scale":"major"},"sections":[{"label":"a","type":"emerge","bars":8,"energy":0.3}],"tracks":[{"role":"pad","engine":"ambient_texture"}]})";
}  // namespace

class TestLlmClient : public QObject {
    Q_OBJECT
private slots:
    void loopbackOnly() {
        QVERIFY(validateLoopbackUrl("http://127.0.0.1:1234/v1").ok());
        QVERIFY(validateLoopbackUrl("http://localhost:1234/v1").ok());
        QVERIFY(validateLoopbackUrl("http://[::1]:1234/v1").ok());
        QVERIFY(!validateLoopbackUrl("https://api.example.com/v1").ok());
        QVERIFY(!validateLoopbackUrl("http://192.168.1.5:1234/v1").ok());
        QVERIFY(!validateLoopbackUrl("http://127.0.0.1.evil.com/v1").ok());
        QVERIFY(!validateLoopbackUrl("ftp://127.0.0.1/").ok());
        QVERIFY(!validateLoopbackUrl("").ok());
        OpenAiCompatibleProvider remote(local({"https://api.example.com/v1", "m"}));
        auto r = remote.complete("s", "u");
        QVERIFY(!r.ok);
        QVERIFY(QString::fromStdString(r.error).contains("net.local_only"));
    }
    void successfulPlan() {
        MockHttpServer srv;
        srv.body = chatReply(kPlan);
        OpenAiCompatibleProvider p(local({srv.url(), "local-test-model", 5000}));
        auto plan = ai::requestPlan(p, "ambient piece", 1);
        QVERIFY2(plan.ok(), plan.ok() ? "" : plan.error().message.c_str());
        QVERIFY(plan.value().provenance.rfind("llm:local-test-model", 0) == 0);
        QVERIFY(srv.lastRequest.contains("POST /v1/chat/completions"));
        QVERIFY(srv.lastRequest.contains("\"stream\":false"));
        QCOMPARE(p.last().httpStatus, 200);
        QVERIFY(!p.isMock());
    }
    void timeoutAndCancellation() {
        MockHttpServer srv;
        srv.silent = true;
        OpenAiCompatibleProvider p(local({srv.url(), "m", 300}));
        QElapsedTimer t; t.start();
        auto r = p.complete("s", "u");
        QVERIFY(!r.ok);
        QVERIFY(QString::fromStdString(r.error).contains("timeout"));
        QVERIFY(t.elapsed() < 5000);
        OpenAiCompatibleProvider c(local({srv.url(), "m", 10000}));
        c.cancel();
        auto rc = c.complete("s", "u");
        QVERIFY(!rc.ok);
        QVERIFY(QString::fromStdString(rc.error).contains("cancel"));
    }
    void schemaFailureAndHttpErrors() {
        MockHttpServer srv;
        srv.body = chatReply("I cannot help with that.");
        OpenAiCompatibleProvider p(local({srv.url(), "m", 3000}));
        ai::RetryReport rep;
        QVERIFY(!ai::requestPlan(p, "x", 2, &rep).ok());
        QCOMPARE(rep.attempts, 2);
        MockHttpServer bad;
        bad.status = 500;
        bad.body = "{\"error\":\"boom\"}";
        OpenAiCompatibleProvider pb(local({bad.url(), "m", 3000}));
        auto r = pb.complete("s", "u");
        QVERIFY(!r.ok);
        QVERIFY(QString::fromStdString(r.error).contains("500"));
        MockHttpServer garbage;
        garbage.body = "not json";
        OpenAiCompatibleProvider pg(local({garbage.url(), "m", 3000}));
        QVERIFY(!pg.complete("s", "u").ok);
    }
    void offlineFallback() {
        QTcpServer probe;
        probe.listen(QHostAddress::LocalHost, 0);
        quint16 port = probe.serverPort();
        probe.close();  // nothing listens here now
        OpenAiCompatibleProvider p(local({QString("http://127.0.0.1:%1/v1").arg(port), "m", 3000}));
        ai::FallbackReport rep;
        auto plan = ai::planWithFallback(&p, "ambient, 60 bpm, 1 minute", 1, 3, &rep);
        QVERIFY(plan.ok());
        QVERIFY(!rep.usedProvider);
        QCOMPARE(plan.value().provenance, std::string("algorithmic"));
        QVERIFY(rep.note.find("fallback") != std::string::npos);
        auto none = ai::planWithFallback(nullptr, "jazz", 1, 3, &rep);
        QVERIFY(none.ok());
    }
    void modelProfiles() {
        QByteArray json = R"json({"profiles":[{"id":"qwen-local","family":"Qwen","displayName":"Qwen (user-supplied local build)","contextTokens":32768,"temperature":0.6,"topP":0.9,"maxTokens":4096}]})json";
        auto ps = parseModelProfiles(json);
        QVERIFY(ps.ok());
        QCOMPARE(ps.value().size(), std::size_t(1));
        auto cfg = applyProfile({"http://127.0.0.1:1234/v1", ""}, ps.value()[0]);
        QCOMPARE(cfg.maxTokens, 4096);
        QCOMPARE(cfg.temperature, 0.6);
        const QByteArray invalidProfiles = R"({"profiles":[{"id":"","contextTokens":-1}]})";
        QVERIFY(!parseModelProfiles(invalidProfiles).ok());
        QVERIFY(!parseModelProfiles("nope").ok());
        QFile f(QString(MG_FIXTURE_DIR) + "/../../models/profiles/qwen.json");
        QVERIFY(f.open(QIODevice::ReadOnly));
        auto shipped = parseModelProfiles(f.readAll());
        QVERIFY(shipped.ok());
        for (const auto& p : shipped.value()) QVERIFY(p.notes.contains("no version"));  // profiles make no hardwired version claims
    }
    // MG-139: with default settings the provider refuses before connecting.
    void offlineDefaultNeverConnects() {
        MockHttpServer srv;
        srv.body = chatReply(kPlan);
        LlmEndpointConfig cfg;
        cfg.baseUrl = srv.url();
        cfg.model = "m";
        cfg.timeoutMs = 2000;
        OpenAiCompatibleProvider p(cfg);
        auto r = p.complete("s", "u");
        QVERIFY(!r.ok);
        QVERIFY(QString::fromStdString(r.error).contains("net.offline"));
        QTest::qWait(200);
        QVERIFY(srv.lastRequest.isEmpty());
    }
    // MG-139 FR-007: redirects are never followed, even to another loopback port.
    void redirectsAreNotFollowed() {
        MockHttpServer target;
        target.body = chatReply(kPlan);
        MockHttpServer redirecting;
        redirecting.status = 302;
        redirecting.extraHeaders = "Location: " + target.url().toUtf8() + "/chat/completions\r\n";
        OpenAiCompatibleProvider p(local({redirecting.url(), "m", 3000}));
        auto r = p.complete("s", "u");
        QVERIFY(!r.ok);
        QTest::qWait(200);
        QVERIFY(!redirecting.lastRequest.isEmpty());
        QVERIFY(target.lastRequest.isEmpty());
    }
};

MG_QTEST_GUILESS_MAIN(test_llm_client, TestLlmClient)
#include "test_llm_client.moc"
